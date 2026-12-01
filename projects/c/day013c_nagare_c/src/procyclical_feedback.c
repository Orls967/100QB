#include "procyclical_feedback.h"

#include <math.h>
#include <string.h>

static double clamp_pf(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double segment_initial_leverage(const NgEcoRule *er) {
    switch (er->category) {
        case NG_ECO_TIER_SOVEREIGN: return 1.8;
        case NG_ECO_TIER_MONEY_MKT: return 3.2;
        case NG_ECO_TIER_CAPITAL_MKT: return 4.5;
        case NG_ECO_TIER_DERIVATIVES: return 6.4;
        case NG_ECO_TIER_INFRA_CLEARING: return 2.1;
        case NG_ECO_TIER_BANKING_CREDIT: return 5.2;
        default: return 7.1;
    }
}

static double compute_haircut_spiral_step(double hc_bps, double price_drop, const NgPolicySpec *ps) {
    double damp = 1.0 - 0.50 * ps->haircut_cap_dampener - 0.20 * ps->buffer_pool_boost;
    damp = clamp_pf(damp, 0.25, 1.0);
    double add = price_drop * 1800.0 * damp;
    return clamp_pf(hc_bps + add, 25.0, 6800.0);
}

static double compute_forced_liquidation(double lev, double hc_bps, double equity, const NgPolicySpec *ps) {
    double max_lev = 10000.0 / (hc_bps + 250.0);
    if (lev <= max_lev) return 0.0;
    double excess_assets = (lev - max_lev) * equity;
    double cushion = 1.0 - 0.35 * ps->repo_backstop - 0.25 * ps->collateral_upgrade;
    cushion = clamp_pf(cushion, 0.30, 1.0);
    return excess_assets * 0.28 * cushion;
}

NgFeedbackReport ng_procyclical_feedback_run(const NgRegistry *reg, const NgModelTables *mt,
                                             int d, int q, int p, int rounds) {
    NgFeedbackReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgPolicySpec *ps = &mt->policies[p];

    if (rounds < 1) rounds = 1;
    if (rounds > 30) rounds = 30;

    double lev[NG_NUM_ECOSYSTEMS];
    double eq[NG_NUM_ECOSYSTEMS];
    double hc[NG_NUM_ECOSYSTEMS];
    double sum_init_lev = 0.0;

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        lev[e] = segment_initial_leverage(er);
        eq[e] = 100.0 * er->liquidity_scale / lev[e];
        hc[e] = ng_eco_effective_haircut_bps(er, q, d);
        sum_init_lev += lev[e];
    }
    rep.initial_leverage = sum_init_lev / (double)NG_NUM_ECOSYSTEMS;

    double cum_price_drop = (1.0 - dp->liquidity_shock) * 0.12;
    for (int r = 0; r < rounds; ++r) {
        double round_sales = 0.0;
        for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
            double forced = compute_forced_liquidation(lev[e], hc[e], eq[e], ps);
            if (forced > 0.0) {
                round_sales += forced;
                double assets = lev[e] * eq[e] - forced;
                double loss = forced * (cum_price_drop * 0.35);
                eq[e] = fmax(1.0, eq[e] - loss);
                lev[e] = clamp_pf(assets / eq[e], 1.0, 15.0);
            }
        }
        rep.cumulative_deleveraging += round_sales;
        double step_drop = (round_sales / 15000.0) * (1.0 - 0.30 * ps->buffer_pool_boost);
        if (step_drop > 0.04) {
            rep.circuit_breaker_trips++;
            step_drop *= 0.55;
        }
        cum_price_drop = clamp_pf(cum_price_drop + step_drop, 0.0, 0.65);
        for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
            hc[e] = compute_haircut_spiral_step(hc[e], step_drop, ps);
        }
    }

    double sum_fin_lev = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) sum_fin_lev += lev[e];
    rep.final_leverage = sum_fin_lev / (double)NG_NUM_ECOSYSTEMS;
    rep.price_impact_pct = cum_price_drop * 100.0;
    rep.margin_spiral_amp = (rep.initial_leverage > 1e-9) ? (1.0 + rep.price_impact_pct / 20.0) : 1.0;
    return rep;
}
