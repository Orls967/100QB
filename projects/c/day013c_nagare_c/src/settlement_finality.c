#include "settlement_finality.h"

#include <math.h>
#include <string.h>

static double clamp_sf(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double eval_dvp_model(const NgEcoRule *er, const NgDisruptionProfile *dp,
                             const NgCapacityRegime *kr, const NgPolicySpec *ps, int model_type) {
    double base_cap = kr->capacity_mult * (1.0 - dp->rtgs_congestion * 0.45);
    double net_relief = (model_type == 1) ? 0.0 : ((model_type == 2) ? er->netting_affinity * 0.25 : (er->netting_affinity * 0.45 + ps->netting_boost * 0.30));
    double effective = base_cap * (1.0 + net_relief + 0.18 * ps->latency_relief);
    double fail_prob = (1.0 - er->benchmark_settled_pct) * (1.0 / clamp_sf(effective, 0.35, 1.80));
    if (model_type == 1) fail_prob *= 1.15;
    if (model_type == 3) fail_prob *= 0.72;
    return clamp_sf(1.0 - fail_prob, 0.30, 0.998);
}

NgSettlementFinalityReport ng_settlement_finality_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                       int d, int k, int p) {
    NgSettlementFinalityReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgCapacityRegime *kr = &mt->capacities[k];
    const NgPolicySpec *ps = &mt->policies[p];

    double s1 = 0.0, s2 = 0.0, s3 = 0.0, s_lag = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double r1 = eval_dvp_model(er, dp, kr, ps, 1);
        double r2 = eval_dvp_model(er, dp, kr, ps, 2);
        double r3 = eval_dvp_model(er, dp, kr, ps, 3);
        s1 += r1;
        s2 += r2;
        s3 += r3;

        if (er->tenor_days <= 2 && er->rtgs_dependency >= 0.70) rep.t0_eligible_ecos++;
        double lag = (er->tenor_days <= 2 ? 1.5 : 18.0) * (1.0 + dp->rtgs_congestion * 2.0) / kr->capacity_mult;
        s_lag += lag;
    }

    rep.dvp_model1_rate = s1 / (double)NG_NUM_ECOSYSTEMS;
    rep.dvp_model2_rate = s2 / (double)NG_NUM_ECOSYSTEMS;
    rep.dvp_model3_rate = s3 / (double)NG_NUM_ECOSYSTEMS;
    rep.finality_lag_hours = s_lag / (double)NG_NUM_ECOSYSTEMS;
    rep.fail_chain_amplification = 1.0 + (1.0 - rep.dvp_model3_rate) * 3.8 * dp->contagion_amp;
    rep.buyin_penalty_bps = (1.0 - rep.dvp_model2_rate) * 650.0;
    return rep;
}
