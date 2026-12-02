#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    double vol_mcm;
    double max_vol_mcm;
    double min_vol_mcm;
    double head_m;
    double inflow_m3s;
    double release_m3s;
    double spill_m3s;
} HydroBasin;

static void init_cascade_basins(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                HydroBasin basins[3]) {
    double ror_cap = (double)reg->ecosystems[4].base_capacity_mw;
    double res_cap = (double)reg->ecosystems[5].base_capacity_mw;
    double psh_cap = (double)reg->ecosystems[6].base_capacity_mw;

    basins[0].max_vol_mcm = res_cap * 1.8;
    basins[0].min_vol_mcm = basins[0].max_vol_mcm * 0.18;
    basins[0].vol_mcm = basins[0].max_vol_mcm * 0.62 * dp->hydro_mult;
    basins[0].head_m = 145.0;
    basins[0].inflow_m3s = 120.0 * dp->hydro_mult;

    basins[1].max_vol_mcm = ror_cap * 0.45;
    basins[1].min_vol_mcm = basins[1].max_vol_mcm * 0.25;
    basins[1].vol_mcm = basins[1].max_vol_mcm * 0.55;
    basins[1].head_m = 42.0;
    basins[1].inflow_m3s = 85.0 * dp->hydro_mult;

    basins[2].max_vol_mcm = psh_cap * 0.65;
    basins[2].min_vol_mcm = basins[2].max_vol_mcm * 0.12;
    basins[2].vol_mcm = basins[2].max_vol_mcm * 0.50;
    basins[2].head_m = 280.0;
    basins[2].inflow_m3s = 12.0;
}

static double step_basin_water_balance(HydroBasin *b, double target_mw, double eco_min_m3s,
                                       double dt_sec) {
    double eff_head = b->head_m * (0.75 + 0.25 * (b->vol_mcm / (b->max_vol_mcm + 1.0)));
    double req_m3s = (target_mw * 1e6) / (9810.0 * 0.89 * eff_head + 1.0);
    if (req_m3s < eco_min_m3s) req_m3s = eco_min_m3s;

    double max_avail_m3s = (b->vol_mcm - b->min_vol_mcm) * 1e6 / dt_sec + b->inflow_m3s;
    if (max_avail_m3s < 0.0) max_avail_m3s = 0.0;
    b->release_m3s = (req_m3s < max_avail_m3s) ? req_m3s : max_avail_m3s;

    double d_vol_mcm = (b->inflow_m3s - b->release_m3s) * dt_sec / 1e6;
    b->vol_mcm += d_vol_mcm;
    b->spill_m3s = 0.0;
    if (b->vol_mcm > b->max_vol_mcm) {
        b->spill_m3s = (b->vol_mcm - b->max_vol_mcm) * 1e6 / dt_sec;
        b->vol_mcm = b->max_vol_mcm;
    } else if (b->vol_mcm < b->min_vol_mcm) {
        b->vol_mcm = b->min_vol_mcm;
    }
    return 9810.0 * 0.89 * eff_head * b->release_m3s / 1e6;
}

void ph_hydro_cascade_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p,
                           PhHydroCascadeResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    HydroBasin basins[3];
    init_cascade_basins(reg, dp, basins);

    double tot_spill_mwh = 0.0;
    double tot_pump_mwh = 0.0;
    int eco_ok = 0;
    const double dt_sec = 3600.0;
    const double eco_min = 24.0;

    for (int hr = 0; hr < 48; ++hr) {
        double load_wave = 0.75 + 0.30 * sin(((double)(hr % 24) - 7.0) / 24.0 * 6.283185307);
        double vre_wave = ((double)mr->vre_share_pct / 100.0) * dp->vre_mult *
                          (0.5 + 0.5 * sin(((double)(hr % 24) - 6.0) / 12.0 * 3.14159265));
        double target_res = 650.0 * dp->demand_mult * load_wave * (1.0 - 0.15 * ps->reserve_margin);
        double gen0 = step_basin_water_balance(&basins[0], target_res, eco_min, dt_sec);
        (void)gen0;

        basins[1].inflow_m3s = basins[0].release_m3s * 0.85 + 30.0 * dp->hydro_mult;
        double gen1 = step_basin_water_balance(&basins[1], 320.0 * load_wave, eco_min * 0.8, dt_sec);
        (void)gen1;

        if (vre_wave > 0.45 && basins[2].vol_mcm < basins[2].max_vol_mcm * 0.90) {
            double pump_mw = 480.0 * (0.5 + 0.5 * ps->storage_boost);
            double pump_m3s = (pump_mw * 0.78 * 1e6) / (9810.0 * basins[2].head_m + 1.0);
            basins[2].vol_mcm = ph_clamp_f64(basins[2].vol_mcm + pump_m3s * dt_sec / 1e6,
                                             basins[2].min_vol_mcm, basins[2].max_vol_mcm);
            tot_pump_mwh += pump_mw;
        } else {
            step_basin_water_balance(&basins[2], 520.0 * load_wave, 5.0, dt_sec);
        }

        tot_spill_mwh += (basins[0].spill_m3s + basins[1].spill_m3s) * 0.35;
        if (basins[0].release_m3s >= eco_min * 0.95) eco_ok++;
    }

    out->reservoir_soc_pct = (basins[0].vol_mcm / (basins[0].max_vol_mcm + 1.0)) * 100.0;
    out->spillway_mwh = tot_spill_mwh;
    out->pumped_arbitrage_mwh = tot_pump_mwh;
    out->eco_flow_compliance_pct = (double)eco_ok / 48.0 * 100.0;
    out->water_value_usd_mwh = ph_clamp_f64(38.0 / (dp->hydro_mult > 0.2 ? dp->hydro_mult : 0.2) *
                                            (1.15 - out->reservoir_soc_pct / 200.0), 15.0, 180.0);
}
