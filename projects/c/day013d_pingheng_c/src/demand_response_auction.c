#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double max_shed_mw;
    double strike_usd_mwh;
    double cleared_mw;
} DrBidder;

static double clear_dr_merit_auction(const PhRegistry *reg, const PhFuelRegime *fr,
                                     const PhPolicySpec *ps, double target_shed_mw,
                                     double *out_cleared_mw) {
    const int dr_ecos[6] = {26, 27, 60, 62, 63, 64};
    DrBidder bids[6];
    for (int i = 0; i < 6; ++i) {
        int e = dr_ecos[i];
        bids[i].eco_id = e;
        bids[i].max_shed_mw = (double)reg->ecosystems[e].base_capacity_mw * 12.0 *
                              (0.25 + 0.45 * ps->dr_peak_shave);
        bids[i].strike_usd_mwh = ((double)reg->ecosystems[e].base_unit_cost / 100.0) *
                                 ((double)fr->fuel_cost_bps / 4200.0) * 0.85;
        bids[i].cleared_mw = 0.0;
    }
    for (int i = 0; i < 6; ++i) {
        for (int j = i + 1; j < 6; ++j) {
            if (bids[j].strike_usd_mwh < bids[i].strike_usd_mwh) {
                DrBidder tmp = bids[i];
                bids[i] = bids[j];
                bids[j] = tmp;
            }
        }
    }

    double acc = 0.0;
    double clear_p = bids[0].strike_usd_mwh;
    for (int i = 0; i < 6 && acc < target_shed_mw; ++i) {
        double take = (target_shed_mw - acc < bids[i].max_shed_mw) ? (target_shed_mw - acc) : bids[i].max_shed_mw;
        bids[i].cleared_mw = take;
        acc += take;
        clear_p = bids[i].strike_usd_mwh;
    }
    *out_cleared_mw = acc;
    return clear_p;
}

void ph_dr_auction_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int f, int p,
                        PhDrAuctionResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhFuelRegime *fr = &mt->fuels[f];
    const PhPolicySpec *ps = &mt->policies[p];

    double ind_mw = (double)reg->ecosystems[26].base_capacity_mw * 36.0;
    double res_mw = (double)reg->ecosystems[27].base_capacity_mw * 36.0;
    double bems_mw = (double)reg->ecosystems[60].base_capacity_mw * 36.0;

    double cbl_tot = 0.0, curt_tot = 0.0, rebound_tot = 0.0;
    double t_in = 22.0, t_wall = 22.0, max_drift = 0.0;
    double t_out = (d == 3) ? 38.0 : 25.0;

    for (int hr = 0; hr < 24; ++hr) {
        double wave = 0.72 + 0.32 * sin(((double)hr - 8.0) / 24.0 * 6.283185307);
        double base_hr = (ind_mw + res_mw + bems_mw) * wave * dp->demand_mult;
        cbl_tot += base_hr;

        if (hr >= 17 && hr <= 20) {
            double req_shed = base_hr * ph_clamp_f64((0.08 + 0.34 * ps->dr_peak_shave) * (dp->id == 1 ? 1.25 : 1.0),
                                                     0.05, 0.55);
            double cleared = 0.0;
            clear_dr_merit_auction(reg, fr, ps, req_shed, &cleared);
            curt_tot += cleared;
            rebound_tot += cleared * 0.42;

            /* 2R2C building thermal mass envelope */
            double q_hvac = 1.0 - (cleared / (base_hr + 1.0));
            t_in += 0.18 * (t_wall - t_in) + 0.12 * (t_out - t_in) * (1.0 - q_hvac);
            t_wall += 0.05 * (t_in - t_wall);
            if (fabs(t_in - 22.0) > max_drift) max_drift = fabs(t_in - 22.0);
        } else {
            t_in += (22.0 - t_in) * 0.35;
            t_wall += (t_in - t_wall) * 0.10;
        }
    }

    double final_cleared = 0.0;
    out->dr_auction_clearing_usd = clear_dr_merit_auction(reg, fr, ps, 2500.0, &final_cleared);
    out->cbl_baseline_mwh = cbl_tot;
    out->dr_curtailed_mwh = curt_tot;
    out->rebound_energy_mwh = rebound_tot;
    out->hvac_thermal_drift_c = max_drift;
}
