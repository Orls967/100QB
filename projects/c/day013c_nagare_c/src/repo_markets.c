#include "domain_analytics.h"

#include <math.h>

static double clamp_rm(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double repo_term_bucket_weight(int tenor_days) {
    if (tenor_days <= 1) return 1.35;
    if (tenor_days <= 7) return 1.22;
    if (tenor_days <= 30) return 1.12;
    if (tenor_days <= 90) return 0.96;
    return 0.75;
}

static double special_vs_gc_spread_bps(const NgEcoRule *er, int d, int f) {
    double base = (er->collateral_tier == 1) ? 14.0 : (er->collateral_tier == 2 ? 28.0 : 52.0);
    double dis = (d == 1 || d == 6) ? 3.2 : (1.0 + 0.25 * (double)d);
    double fund = 1.0 + 0.18 * (double)f;
    return base * dis * fund;
}

static double central_bank_window_uptake(double rollover_ok, const NgPolicySpec *ps, const NgFundingRegime *fr) {
    double shortfall = 1.0 - rollover_ok;
    if (shortfall < 0.0) shortfall = 0.0;
    double stigma_drag = 1.0 - clamp_rm(fr->spread_bps / 3000.0, 0.0, 0.35);
    return clamp_rm(ps->repo_backstop * (0.35 + shortfall * 1.45) * stigma_drag, 0.0, 0.95);
}

static double collateral_reuse_velocity(int tier, double rollover_ok, double special_bps) {
    double base = (tier == 1) ? 2.9 : ((tier == 2) ? 2.1 : ((tier == 3) ? 1.4 : 0.8));
    double scarcity = 1.0 - clamp_rm(special_bps / 600.0, 0.0, 0.55);
    return clamp_rm(base * rollover_ok * scarcity, 0.2, 3.5);
}

static double evaluate_segment_repo(const NgEcoRule *er, const NgDisruptionProfile *dp,
                                    const NgFundingRegime *fr, const NgPolicySpec *ps,
                                    int d, int f, double *out_reuse, double *out_cb, double *out_special) {
    double short_bias = repo_term_bucket_weight(er->tenor_days);
    double freeze_drag = (d == 1) ? 0.38 : (1.0 - dp->liquidity_shock) * 0.45;
    double rollover_ok = (1.0 - freeze_drag * short_bias) * (1.0 - fr->spread_bps / 8000.0)
                       + 0.34 * ps->repo_backstop + 0.14 * ps->collateral_upgrade;
    rollover_ok = clamp_rm(rollover_ok, 0.15, 0.99);

    double special = special_vs_gc_spread_bps(er, d, f);
    double reuse = collateral_reuse_velocity(er->collateral_tier, rollover_ok, special);
    double cb = central_bank_window_uptake(rollover_ok, ps, fr);

    if (out_reuse) *out_reuse = reuse;
    if (out_cb) *out_cb = cb;
    if (out_special) *out_special = special;
    return rollover_ok;
}

static double compute_term_ladder_concentration(const NgRegistry *reg) {
    double overnight = 0.0;
    double total = 0.0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        double v = reg->ecosystems[i].liquidity_scale;
        total += v;
        if (reg->ecosystems[i].tenor_days <= 7) overnight += v;
    }
    return (total > 1e-9) ? (overnight / total) : 0.0;
}

NgDomainMetric ng_analyze_repo_markets(const NgRegistry *reg, const NgModelTables *mt, int d, int f, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgPolicySpec *ps = &mt->policies[p];

    double rollover_sum = 0.0;
    double reuse_sum = 0.0;
    double backstop_sum = 0.0;
    double special_sum = 0.0;

    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        const NgEcoRule *er = &reg->ecosystems[i];
        double reuse = 0.0, cb = 0.0, special = 0.0;
        double roll = evaluate_segment_repo(er, dp, fr, ps, d, f, &reuse, &cb, &special);
        rollover_sum += roll;
        reuse_sum += reuse;
        backstop_sum += cb;
        special_sum += special;
    }

    double conc = compute_term_ladder_concentration(reg);
    out.metric_a = rollover_sum / (double)NG_NUM_ECOSYSTEMS;
    out.metric_b = reuse_sum / (double)NG_NUM_ECOSYSTEMS;
    out.metric_c = (backstop_sum / (double)NG_NUM_ECOSYSTEMS) + conc * 0.1 + (special_sum / 60000.0);
    out.stress_score = 1.0 - out.metric_a;
    out.passed = (isfinite(out.metric_a) && isfinite(out.metric_b) && out.metric_a > 0.0) ? 1 : 0;
    return out;
}
