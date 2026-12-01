#include "repo_triparty.h"

#include <math.h>
#include <string.h>

static double clamp_rt(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double gc_basket_eligibility_weight(const NgEcoRule *er, const NgQualityRegime *qr) {
    double tier_w = (er->collateral_tier == 1) ? 1.00 : ((er->collateral_tier == 2) ? 0.82 : 0.45);
    return clamp_rt(tier_w * qr->tier1_share, 0.15, 1.0);
}

static double triparty_unwind_latency_drag(const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double raw = dp->rtgs_congestion * 95.0;
    double relief = 1.0 - 0.35 * ps->latency_relief;
    return raw * clamp_rt(relief, 0.40, 1.0);
}

static double compute_gc_substitution_buffer(double on_vol, double term_vol, const NgPolicySpec *ps) {
    return (on_vol + term_vol) * (0.04 + 0.08 * ps->buffer_pool_boost + 0.03 * ps->collateral_upgrade);
}

NgRepoTripartyReport ng_repo_triparty_eval(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p) {
    NgRepoTripartyReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    double on_vol = reg->ecosystems[0].liquidity_scale * 100.0;
    double term_vol = reg->ecosystems[1].liquidity_scale * 100.0;
    rep.overnight_roll_share = on_vol / (on_vol + term_vol + 1e-9);

    double basket_sum = 0.0;
    int basket_cnt = 0;
    for (int e = 0; e <= 8; ++e) {
        basket_sum += gc_basket_eligibility_weight(&reg->ecosystems[e], qr);
        basket_cnt++;
    }
    double avg_elig = (basket_cnt > 0) ? (basket_sum / (double)basket_cnt) : qr->tier1_share;

    double freeze = (d == 1) ? 0.36 : (1.0 - dp->liquidity_shock) * 0.42;
    rep.gc_basket_fill_pct = clamp_rt((1.0 - freeze) * avg_elig + 0.32 * ps->repo_backstop + 0.18 * ps->collateral_upgrade,
                                      0.25, 0.99);
    rep.fail_to_deliver_bps = (1.0 - rep.gc_basket_fill_pct) * 420.0 + triparty_unwind_latency_drag(dp, ps);
    rep.triparty_agent_buffer = compute_gc_substitution_buffer(on_vol, term_vol, ps);
    return rep;
}
