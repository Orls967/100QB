#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int cohort_id;
    double plug_in_frac;
    double target_soc;
    double cur_soc;
    double max_kw;
    double v2g_willingness;
} EvCohort;

static void init_ev_cohorts(EvCohort cohorts[6], const PhPolicySpec *ps) {
    const double plugs[6] = {0.85, 0.78, 0.65, 0.45, 0.72, 0.90};
    const double targets[6] = {0.85, 0.80, 0.90, 0.75, 0.88, 0.92};
    for (int c = 0; c < 6; ++c) {
        cohorts[c].cohort_id = c;
        cohorts[c].plug_in_frac = plugs[c];
        cohorts[c].target_soc = targets[c];
        cohorts[c].cur_soc = 0.45 + 0.04 * (double)c;
        cohorts[c].max_kw = 22.0 + (double)c * 8.0;
        cohorts[c].v2g_willingness = 0.35 + 0.45 * ps->storage_boost;
    }
}

void ph_ev_v2g_fleet_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p,
                          PhEvV2gFleetResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhPolicySpec *ps = &mt->policies[p];

    double v2g_mw = (double)reg->ecosystems[22].base_capacity_mw * 36.0;
    double pub_mw = (double)reg->ecosystems[58].base_capacity_mw * 36.0;
    double dep_mw = (double)reg->ecosystems[59].base_capacity_mw * 36.0;

    EvCohort cohorts[6];
    init_ev_cohorts(cohorts, ps);

    double dep_mwh = 0.0;
    double soc_sum = 0.0;
    double reg_rev = 0.0;

    for (int hr = 0; hr < 24; ++hr) {
        double fleet_soc = 0.0;
        for (int c = 0; c < 6; ++c) {
            if (hr >= 0 && hr <= 5) {
                double need = cohorts[c].target_soc - cohorts[c].cur_soc;
                if (need > 0.0) {
                    double chg = (dep_mw / 6.0) * cohorts[c].plug_in_frac *
                                 (0.50 + 0.30 * ps->dr_peak_shave);
                    dep_mwh += chg;
                    cohorts[c].cur_soc = ph_clamp_f64(cohorts[c].cur_soc + 0.06, 0.2, 0.94);
                }
            } else if (hr >= 17 && hr <= 21) {
                double dis = (v2g_mw / 6.0) * cohorts[c].v2g_willingness * dp->demand_mult;
                reg_rev += dis * 0.032;
                cohorts[c].cur_soc = ph_clamp_f64(cohorts[c].cur_soc - 0.05 * dp->demand_mult, 0.15, 0.94);
            }
            fleet_soc += cohorts[c].cur_soc;
        }
        soc_sum += (fleet_soc / 6.0);
    }

    out->public_dc_util_pct = ph_clamp_f64(34.0 * dp->demand_mult * (pub_mw > 100.0 ? 1.0 : 0.9),
                                           15.0, 92.0);
    out->depot_smart_mwh = dep_mwh;
    out->v2g_reg_revenue_kusd = reg_rev;
    out->fleet_avg_soc_pct = (soc_sum / 24.0) * 100.0;
}
