#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int eco_id;
    double s_mva;
    double h_sec;
    double e_kin_mws;
    double rocof_limit_hz_s;
    double gfm_share;
} SyncUnitGroup;

static void build_inertia_portfolio(const PhRegistry *reg, const PhMixRegime *mr,
                                    const PhPolicySpec *ps,
                                    SyncUnitGroup groups[PH_NUM_ECOSYSTEMS], int *out_ng) {
    int ng = 0;
    double vre_f = (double)mr->vre_share_pct / 100.0;
    for (int e = 0; e < PH_NUM_ECOSYSTEMS; ++e) {
        const PhEcoRule *er = &reg->ecosystems[e];
        if (er->profile_type == PROFILE_MARKET_OP || er->profile_type == PROFILE_FLEX_LOAD) continue;
        SyncUnitGroup *g = &groups[ng++];
        g->eco_id = e;
        g->s_mva = (double)er->base_capacity_mw * er->supply_scale;
        g->h_sec = (double)er->freq_inertia_bps / 1000.0;
        g->rocof_limit_hz_s = 1.0;
        g->gfm_share = 0.0;
        if (er->category == ECO_CAT_VRE) {
            g->h_sec *= (1.0 - 0.65 * vre_f);
            g->s_mva *= (0.4 + 0.8 * vre_f);
            g->gfm_share = 0.15 + 0.35 * ps->storage_boost;
            g->h_sec += g->gfm_share * 2.5;
        } else if (er->category == ECO_CAT_STORAGE) {
            g->gfm_share = 0.45 + 0.45 * ps->storage_boost;
            g->h_sec += 2.2 * ps->storage_boost;
        }
        g->e_kin_mws = g->s_mva * g->h_sec;
    }
    *out_ng = ng;
}

static double sim_24h_inertia_trajectory(const SyncUnitGroup groups[PH_NUM_ECOSYSTEMS], int ng,
                                         double floor_h) {
    double min_margin = 1e9;
    for (int hr = 0; hr < 24; ++hr) {
        double solar_w = (hr >= 7 && hr <= 17) ? sin((double)(hr - 7) / 10.0 * 3.14159265) : 0.0;
        double tot_kin = 0.0;
        double tot_mva = 0.0;
        for (int i = 0; i < ng; ++i) {
            double commit = 1.0;
            if (groups[i].eco_id >= 11 && groups[i].eco_id <= 13) {
                commit = 0.2 + 0.8 * solar_w;
            } else if (groups[i].eco_id == 0 || groups[i].eco_id == 1) {
                commit = 1.0 - 0.35 * solar_w;
            }
            tot_kin += groups[i].e_kin_mws * commit;
            tot_mva += groups[i].s_mva * commit;
        }
        double h_hr = tot_kin / (tot_mva > 1.0 ? tot_mva : 1.0);
        double marg = h_hr - floor_h;
        if (marg < min_margin) min_margin = marg;
    }
    return min_margin;
}

double ph_sync_inertia_floor_check(const PhRegistry *reg, const PhModelTables *mt, int m, int p) {
    const PhMixRegime *mr = &mt->mixes[m];
    const PhPolicySpec *ps = &mt->policies[p];

    SyncUnitGroup groups[PH_NUM_ECOSYSTEMS];
    int ng = 0;
    build_inertia_portfolio(reg, mr, ps, groups, &ng);
    double floor_h = (double)mr->inertia_floor_bps / 2000.0;
    return sim_24h_inertia_trajectory(groups, ng, floor_h);
}
