#include "domain_analytics.h"

#include <math.h>

static double clamp_dr(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double reserve_composition_score(const NgQualityRegime *qr, const NgEcoRule *da, const NgPolicySpec *ps) {
    double tbill_share = qr->tier1_share * 0.65;
    double cash_share = qr->tier1_share * 0.20;
    double risk_share = 1.0 - (tbill_share + cash_share);
    double hair = da->base_haircut_bps / 5000.0;
    double raw = tbill_share * 0.99 + cash_share * 1.00 + risk_share * (1.0 - hair);
    return clamp_dr(raw + 0.10 * ps->collateral_upgrade + 0.08 * ps->buffer_pool_boost, 0.35, 1.05);
}

static double depeg_deviation_bps(double backing_ratio, double run_velocity) {
    double gap = fmax(0.0, 1.0 - backing_ratio);
    return gap * 10000.0 * (0.45 + run_velocity * 1.25);
}

NgDomainMetric ng_analyze_digital_reserves(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    const NgEcoRule *da = &reg->ecosystems[54];
    const NgEcoRule *sc = &reg->ecosystems[55];

    double backing_ratio = reserve_composition_score(qr, da, ps);
    double run_velocity = (d == 7 ? 0.58 : (1.0 - dp->liquidity_shock) * 0.65)
                        * (1.0 - 0.35 * ps->buffer_pool_boost) * (sc->rtgs_dependency);
    double depeg = depeg_deviation_bps(backing_ratio, run_velocity);
    double gate_latency = 1.0 + run_velocity * 4.5 / (1.0 + 0.4 * ps->latency_relief) + depeg * 0.002;

    out.metric_a = backing_ratio;
    out.metric_b = run_velocity;
    out.metric_c = gate_latency;
    out.stress_score = fmin(1.0, run_velocity * 1.25);
    out.passed = (isfinite(backing_ratio) && isfinite(run_velocity) && backing_ratio > 0.0) ? 1 : 0;
    return out;
}
