#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double vre_avail_mw;
    double curt_mw;
    double redispatch_up_mw;
    double redispatch_down_mw;
    double cost_usd;
} RedispatchNode;

static void eval_vre_curtailment_hour(const PhRegistry *reg, const PhDisruptionProfile *dp,
                                      const PhMixRegime *mr, const PhPolicySpec *ps, int hr,
                                      RedispatchNode nodes[PH_NUM_ECOSYSTEMS], double *out_cost) {
    double vre_share = (double)mr->vre_share_pct / 100.0;
    double solar_w = (hr >= 6 && hr <= 18) ? sin((double)(hr - 6) / 12.0 * 3.14159265) : 0.0;
    double wind_w = 0.45 + 0.25 * cos((double)hr / 24.0 * 6.283185307);
    double hr_cost = 0.0;

    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        nodes[e].eco_id = e;
        nodes[e].vre_avail_mw = 0.0;
        nodes[e].curt_mw = 0.0;
        nodes[e].redispatch_up_mw = 0.0;
        nodes[e].redispatch_down_mw = 0.0;
        nodes[e].cost_usd = 0.0;

        if (er->category == ECO_CAT_VRE) {
            double w = (e >= 11 && e <= 13) ? solar_w : wind_w;
            double avail = (double)er->base_capacity_mw * 12.0 * w * dp->vre_mult * (0.5 + vre_share);
            double grid_absorb = (double)er->base_capacity_mw * 8.5 * (1.0 + 0.35 * ps->storage_boost +
                                                                       0.20 * ps->interconnector_coord);
            nodes[e].vre_avail_mw = avail;
            if (avail > grid_absorb) {
                nodes[e].curt_mw = avail - grid_absorb;
                nodes[e].redispatch_down_mw = nodes[e].curt_mw * 0.65;
                nodes[e].cost_usd = nodes[e].curt_mw * 18.0 * (1.0 - 0.30 * ps->storage_boost);
            }
        } else if (er->category == ECO_CAT_THERMAL && er->id != 3) {
            double ramp_up = (double)er->base_capacity_mw * 2.5 * (1.0 - solar_w);
            nodes[e].redispatch_up_mw = ramp_up;
            nodes[e].cost_usd = ramp_up * ((double)er->base_unit_cost / 100.0) * 0.25;
        }
        hr_cost += nodes[e].cost_usd;
    }
    *out_cost = hr_cost;
}

double ph_curtailment_redispatch_cost(const PhRegistry *reg, const PhModelTables *mt, int d, int m, int p) {
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    RedispatchNode nodes[PH_NUM_ECOSYSTEMS];
    double total_cost = 0.0;
    for (int hr = 0; hr < 24; ++hr) {
        double c = 0.0;
        eval_vre_curtailment_hour(reg, dp, mr, ps, hr, nodes, &c);
        total_cost += c;
    }
    return total_cost / 1000.0;
}
