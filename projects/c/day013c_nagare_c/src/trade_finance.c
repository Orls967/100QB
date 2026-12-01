#include "domain_analytics.h"

#include <math.h>

static double clamp_tf(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double lc_rollover_rate(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double base = 0.88 - (1.0 - dp->liquidity_shock) * 0.36;
    double lift = 0.16 * ps->fx_swap_bridge + 0.12 * ps->repo_backstop;
    double tenor_adj = (er->tenor_days <= 90) ? 1.02 : 0.96;
    return clamp_tf((base + lift) * tenor_adj, 0.25, 0.99);
}

static double supply_chain_factoring_spread_bps(const NgEcoRule *er, const NgFundingRegime *fr, int d) {
    double base = fr->spread_bps * 0.22 + (er->base_haircut_bps * 0.18);
    if (d == 5 || d == 7 || d == 9) base *= 1.35;
    return base;
}

NgDomainMetric ng_analyze_trade_finance(const NgRegistry *reg, const NgModelTables *mt, int d, int f, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgPolicySpec *ps = &mt->policies[p];

    double fx_basis_sum = 0.0;
    double trade_fill_sum = 0.0;
    double eca_cover_sum = 0.0;
    double scf_spread_sum = 0.0;

    static const int kTradeEcos[8] = {13, 14, 15, 48, 49, 50, 51, 52};
    for (int idx = 0; idx < 8; ++idx) {
        const NgEcoRule *er = &reg->ecosystems[kTradeEcos[idx]];
        double basis = (fr->spread_bps * 0.14 + (d == 5 ? 140.0 : 35.0 * (1.0 - dp->liquidity_shock)))
                     * (1.0 - 0.52 * ps->fx_swap_bridge);
        double roll = lc_rollover_rate(er, dp, ps);
        double fill = clamp_tf((0.86 - basis / 900.0) * 0.6 + roll * 0.4 + 0.06 * ps->fx_swap_bridge, 0.25, 0.99);
        double eca = (er->exposure_limit_bps / 10000.0) * fill;
        double scf = supply_chain_factoring_spread_bps(er, fr, d);

        fx_basis_sum += basis;
        trade_fill_sum += fill;
        eca_cover_sum += eca;
        scf_spread_sum += scf;
    }

    out.metric_a = fx_basis_sum / 8.0;
    out.metric_b = trade_fill_sum / 8.0;
    out.metric_c = (eca_cover_sum / 8.0) + (scf_spread_sum / 80000.0);
    out.stress_score = 1.0 - out.metric_b;
    out.passed = (isfinite(out.metric_a) && isfinite(out.metric_b) && out.metric_b > 0.0) ? 1 : 0;
    return out;
}
