#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double p_in_bar;
    double p_out_bar;
    double linepack_mwh;
    double flow_mwh_hr;
    double compressor_mw;
} GasZoneState;

typedef struct {
    double tank_level_mwh;
    double tank_cap_mwh;
    double boiloff_rate;
    double regas_rate_mwh_hr;
    int berth_queue;
} LngTerminalState;

typedef struct {
    double yard_tons;
    double max_tons;
    double burn_rate_t_hr;
    double rail_delivery_t_hr;
    double moisture_derate;
} CoalYardState;

static void init_gas_zones(double pipe_cap, double scarcity, double hedge_buf,
                           GasZoneState zones[5]) {
    for (int z = 0; z < 5; ++z) {
        zones[z].p_in_bar = (72.0 - (double)z * 3.5) * scarcity;
        zones[z].p_out_bar = 44.0 - (double)z * 2.0;
        zones[z].linepack_mwh = (pipe_cap / 5.0) * 1.45 * scarcity * hedge_buf;
        zones[z].flow_mwh_hr = 0.0;
        zones[z].compressor_mw = 0.0;
    }
}

static double step_gas_weymouth_24h(GasZoneState zones[5], double pipe_cap, double gas_cap,
                                    double scarcity) {
    double tot_lp = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double wave = 0.75 + 0.30 * sin(((double)hr - 7.0) / 24.0 * 6.283185307);
        double zone_draw = (gas_cap / 5.0) * 0.032 * wave;
        for (int z = 0; z < 5; ++z) {
            double dp2 = fabs(zones[z].p_in_bar * zones[z].p_in_bar -
                              zones[z].p_out_bar * zones[z].p_out_bar);
            double weymouth = 4.2 * sqrt(dp2 + 1.0) * scarcity;
            zones[z].flow_mwh_hr = weymouth;
            zones[z].compressor_mw = weymouth * 0.018;
            zones[z].linepack_mwh = ph_clamp_f64(
                zones[z].linepack_mwh + weymouth - zone_draw,
                (pipe_cap / 5.0) * 0.35, (pipe_cap / 5.0) * 2.60);
            if (z < 4) {
                zones[z + 1].p_in_bar = ph_clamp_f64(zones[z].p_out_bar * 1.08, 35.0, 75.0);
            }
        }
    }
    for (int z = 0; z < 5; ++z) tot_lp += zones[z].linepack_mwh;
    return tot_lp;
}

static void sim_lng_terminal_24h(LngTerminalState *lng, double lng_cap, double scarcity,
                                 int is_heatwave, double *out_sendout, double *out_boiloff_pct) {
    lng->tank_cap_mwh = lng_cap * 18.0;
    lng->tank_level_mwh = lng->tank_cap_mwh * 0.62 * scarcity;
    lng->boiloff_rate = is_heatwave ? 0.0018 : 0.0012;
    lng->berth_queue = (scarcity < 0.8) ? 3 : 1;

    double send_sum = 0.0;
    double boil_sum = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double cargo = (hr == 6 || hr == 18) ? (lng->tank_cap_mwh * 0.08 * scarcity) : 0.0;
        double boil = lng->tank_level_mwh * lng->boiloff_rate;
        double req = lng_cap * 0.12 * scarcity;
        double send = (req < lng->tank_level_mwh * 0.25) ? req : (lng->tank_level_mwh * 0.25);
        lng->tank_level_mwh = ph_clamp_f64(lng->tank_level_mwh + cargo - boil - send,
                                           lng->tank_cap_mwh * 0.08, lng->tank_cap_mwh);
        send_sum += send;
        boil_sum += boil;
    }
    *out_sendout = send_sum / 24.0;
    *out_boiloff_pct = (send_sum > 1.0) ? (boil_sum / send_sum * 100.0) : 0.12;
}

static double sim_coal_stockpile_days(CoalYardState *cy, double coal_cap, double scarcity,
                                      double hedge_buf, int is_storm) {
    cy->max_tons = coal_cap * 1.25;
    cy->yard_tons = cy->max_tons * 0.58 * scarcity * hedge_buf;
    cy->moisture_derate = is_storm ? 0.92 : 1.0;
    cy->burn_rate_t_hr = (coal_cap * 0.032) / cy->moisture_derate;
    cy->rail_delivery_t_hr = (coal_cap * 0.028) * scarcity * (is_storm ? 0.70 : 1.0);

    for (int day = 0; day < 7; ++day) {
        cy->yard_tons = ph_clamp_f64(
            cy->yard_tons + (cy->rail_delivery_t_hr - cy->burn_rate_t_hr) * 24.0,
            0.0, cy->max_tons);
    }
    double days = cy->yard_tons / (cy->burn_rate_t_hr * 24.0 + 1.0);
    return ph_clamp_f64(days, 3.0, 90.0);
}

void ph_fuel_supply_chain_eval(const PhRegistry *reg, const PhModelTables *mt,
                               int d, int f, int p, PhFuelChainResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhPolicySpec *ps = &mt->policies[p];

    double gas_cap = (double)reg->ecosystems[43].base_capacity_mw * 36.0;
    double coal_cap = (double)reg->ecosystems[44].base_capacity_mw * 36.0;
    double bio_cap = (double)reg->ecosystems[45].base_capacity_mw * 36.0;
    double lng_cap = (double)reg->ecosystems[46].base_capacity_mw * 36.0;
    double pipe_cap = (double)reg->ecosystems[47].base_capacity_mw * 36.0;

    double scarcity = (dp->id == 6) ? 0.62 : ((dp->id == 7) ? 0.78 : 1.0);
    double hedge_buf = 1.0 + 0.18 * ps->contract_hedge + 0.12 * ps->reserve_margin;

    GasZoneState zones[5];
    init_gas_zones(pipe_cap, scarcity, hedge_buf, zones);
    out->gas_linepack_mwh = step_gas_weymouth_24h(zones, pipe_cap, gas_cap, scarcity);

    LngTerminalState lng;
    memset(&lng, 0, sizeof(lng));
    sim_lng_terminal_24h(&lng, lng_cap, scarcity, (d == 3),
                         &out->lng_sendout_mwh_hr, &out->lng_boiloff_loss_pct);

    CoalYardState cy;
    memset(&cy, 0, sizeof(cy));
    out->coal_stockpile_days = sim_coal_stockpile_days(&cy, coal_cap, scarcity, hedge_buf, (d == 4));

    out->biofuel_blend_pct = ph_clamp_f64((bio_cap / (gas_cap + coal_cap + 1.0)) * 100.0 *
                                          (1.0 + 0.35 * ps->emission_enforce), 1.0, 28.0);
    out->fuel_adequacy_score = ph_clamp_f64(scarcity * (0.72 + 0.15 * ps->contract_hedge +
                                                        0.13 * ps->reserve_margin -
                                                        (double)fr->fuel_cost_bps / 80000.0),
                                            0.15, 1.0);
    out->bottleneck_flag = (out->fuel_adequacy_score < 0.60) ? 1 : 0;
}
