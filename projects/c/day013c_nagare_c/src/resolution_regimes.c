#include "domain_analytics.h"

#include <math.h>

static double clamp_rr(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double tlac_mrel_loss_absorption(const NgEcoRule *er, const NgPolicySpec *ps) {
    double tier_buf = 0.04 * (double)(4 - er->collateral_tier);
    double pol_buf = 0.08 * ps->buffer_pool_boost;
    double cat_buf = (er->category == NG_ECO_TIER_BANKING_CREDIT) ? 0.14 : 0.10;
    return clamp_rr(cat_buf + tier_buf + pol_buf, 0.06, 0.38);
}

static double resolution_stay_effectiveness(const NgEcoRule *er, int d, const NgPolicySpec *ps) {
    double base = 0.62 + 0.20 * er->netting_affinity + 0.14 * ps->netting_boost;
    if (d == 8 || d == 9) base -= 0.10;
    return clamp_rr(base, 0.30, 0.96);
}

static double bridge_bank_liquidity_need(double loss_pressure, double bailin_cap, double stay_eff,
                                         const NgPolicySpec *ps) {
    double residual = fmax(0.0, loss_pressure - bailin_cap);
    double stay_relief = 1.0 - 0.35 * stay_eff;
    double backstop_relief = 1.0 - 0.40 * ps->repo_backstop;
    return fmax(0.0, residual * stay_relief * backstop_relief);
}

NgDomainMetric ng_analyze_resolution_regimes(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgPolicySpec *ps = &mt->policies[p];

    double bailin_sum = 0.0;
    double bridge_sum = 0.0;
    double stay_sum = 0.0;
    int triggered = 0;

    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        const NgEcoRule *er = &reg->ecosystems[i];
        double loss_pressure = (er->default_loss_bps / 1000.0) * dp->default_mult * (1.0 - 0.30 * ps->buffer_pool_boost);
        if (loss_pressure > 0.42) triggered++;
        double bailin_cap = tlac_mrel_loss_absorption(er, ps);
        double stay_eff = resolution_stay_effectiveness(er, d, ps);
        double bridge_need = bridge_bank_liquidity_need(loss_pressure, bailin_cap, stay_eff, ps);

        bailin_sum += bailin_cap;
        bridge_sum += bridge_need;
        stay_sum += stay_eff;
    }

    out.metric_a = bailin_sum / (double)NG_NUM_ECOSYSTEMS;
    out.metric_b = bridge_sum / (double)NG_NUM_ECOSYSTEMS;
    out.metric_c = ((double)triggered / (double)NG_NUM_ECOSYSTEMS) * 0.8 + (stay_sum / (double)NG_NUM_ECOSYSTEMS) * 0.2;
    out.stress_score = fmin(1.0, out.metric_b * 1.6 + ((double)triggered / (double)NG_NUM_ECOSYSTEMS) * 0.4);
    out.passed = (isfinite(out.metric_a) && isfinite(out.metric_b)) ? 1 : 0;
    return out;
}
