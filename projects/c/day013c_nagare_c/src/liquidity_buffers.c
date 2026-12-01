#include "domain_analytics.h"

#include <math.h>

static double clamp_lb(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double asset_encumbrance_ratio(const NgEcoRule *er, int d, const NgPolicySpec *ps) {
    double base = 0.14 + 0.06 * (double)er->collateral_tier;
    double relief = 0.12 * ps->collateral_upgrade + 0.08 * ps->repo_backstop;
    if (d == 1 || d == 7 || d == 8 || d == 9) base += 0.14;
    return clamp_lb(base - relief, 0.05, 0.82);
}

static double hqla_haircut_adjusted_stock(const NgEcoRule *er, const NgQualityRegime *qr,
                                          const NgPolicySpec *ps, double enc_ratio) {
    double tier_fac = 1.0 - (double)(er->collateral_tier - 1) * 0.16;
    double unencumbered = 1.0 - enc_ratio;
    double raw = tier_fac * qr->tier1_share * unencumbered;
    double lift = 0.25 * ps->collateral_upgrade + 0.20 * ps->buffer_pool_boost;
    return clamp_lb(raw + lift, 0.08, 1.25);
}

static double stressed_30d_outflow(const NgEcoRule *er, const NgDisruptionProfile *dp) {
    double tenor_fac = (er->tenor_days <= 30) ? 1.15 : ((er->tenor_days <= 180) ? 0.92 : 0.78);
    double run_fac = 0.35 + (1.0 - dp->liquidity_shock) * 0.55;
    return clamp_lb(run_fac * tenor_fac, 0.12, 1.10);
}

static double intraday_buffer_adequacy(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double need = er->rtgs_dependency * (0.40 + dp->rtgs_congestion * 0.80);
    double avail = 0.55 + 0.25 * ps->repo_backstop + 0.20 * ps->latency_relief;
    return clamp_lb(avail / (need + 0.08), 0.25, 2.50);
}

NgDomainMetric ng_analyze_liquidity_buffers(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    double lcr_sum = 0.0;
    double nsfr_sum = 0.0;
    double absorb_sum = 0.0;
    double intraday_sum = 0.0;

    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        const NgEcoRule *er = &reg->ecosystems[i];
        double enc = 0.14 + 0.06 * (double)er->collateral_tier + (1.0 - dp->liquidity_shock) * 0.16
                   - 0.10 * ps->collateral_upgrade;
        enc = clamp_lb(enc, 0.05, 0.80);

        double hqla = hqla_haircut_adjusted_stock(er, qr, ps, enc);
        double outflow = stressed_30d_outflow(er, dp);
        double lcr = hqla / (outflow + 0.05);
        double nsfr = (0.88 + 0.18 * ps->repo_backstop) / (0.82 + 0.25 * (1.0 - dp->liquidity_shock));
        double absorb = fmin(1.0, hqla / (outflow + 0.10));
        double id_buf = intraday_buffer_adequacy(er, dp, ps);

        lcr_sum += lcr;
        nsfr_sum += nsfr;
        absorb_sum += absorb;
        intraday_sum += id_buf;
    }

    (void)asset_encumbrance_ratio;
    out.metric_a = lcr_sum / (double)NG_NUM_ECOSYSTEMS;
    out.metric_b = nsfr_sum / (double)NG_NUM_ECOSYSTEMS;
    out.metric_c = (absorb_sum / (double)NG_NUM_ECOSYSTEMS) * 0.80 + (intraday_sum / (double)NG_NUM_ECOSYSTEMS) * 0.10;
    out.stress_score = clamp_lb(1.0 - (absorb_sum / (double)NG_NUM_ECOSYSTEMS), 0.0, 1.0);
    out.passed = (isfinite(out.metric_a) && isfinite(out.metric_b) && out.metric_a > 0.0) ? 1 : 0;
    return out;
}
