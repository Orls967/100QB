#include "ccp_default_management.h"

#include <math.h>
#include <string.h>

static double clamp_dmp(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double hedge_portfolio_efficiency(int d, const NgContractRule *mr, const NgPolicySpec *ps) {
    double base = 0.62 + 0.25 * mr->netting_boost + 0.14 * ps->netting_boost;
    double drag = (1.0 - (double)d * 0.04);
    if (drag < 0.55) drag = 0.55;
    return clamp_dmp(base * drag, 0.25, 0.94);
}

static double auction_bid_shading_bps(const NgDisruptionProfile *dp, const NgPolicySpec *ps, int num_def) {
    double base = 45.0 + (double)num_def * 22.0 + (1.0 - dp->liquidity_shock) * 180.0;
    double relief = 1.0 - 0.32 * ps->repo_backstop - 0.20 * ps->buffer_pool_boost;
    return clamp_dmp(base * relief, 15.0, 650.0);
}

static double asset_class_auction_depth(int eco_id, const NgDisruptionProfile *dp) {
    double base = (eco_id == 16 || eco_id == 19 || eco_id == 25) ? 0.92 : 0.78;
    double stress = 1.0 - (1.0 - dp->liquidity_shock) * 0.35;
    return clamp_dmp(base * stress, 0.35, 0.98);
}

static double juniorization_penalty_factor(int auctions_cleared, int total_auctions) {
    if (total_auctions <= 0) return 0.35;
    double miss_frac = (double)(total_auctions - auctions_cleared) / (double)total_auctions;
    return clamp_dmp(0.25 + 0.45 * miss_frac, 0.20, 0.75);
}

NgDmpReport ng_ccp_dmp_simulate(const NgRegistry *reg, const NgModelTables *mt,
                                int d, int m, int p, int defaulted_members) {
    NgDmpReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    if (defaulted_members < 1) defaulted_members = 1;
    if (defaulted_members > 8) defaulted_members = 8;

    rep.hedged_risk_reduction = hedge_portfolio_efficiency(d, mr, ps);
    rep.bid_shading_discount_bps = auction_bid_shading_bps(dp, ps, defaulted_members);

    double total_notional = 0.0;
    double weighted_depth = 0.0;
    for (int e = 15; e <= 25; ++e) {
        double notional = 100.0 * reg->ecosystems[e].liquidity_scale;
        total_notional += notional;
        weighted_depth += notional * asset_class_auction_depth(e, dp);
    }
    double avg_depth = (total_notional > 1e-9) ? (weighted_depth / total_notional) : 0.75;
    double defaulted_notional = total_notional * ((double)defaulted_members / 12.0);
    double residual_after_hedge = defaulted_notional * (1.0 - rep.hedged_risk_reduction);

    double rec = 0.92 * avg_depth - (rep.bid_shading_discount_bps / 1200.0) + 0.08 * ps->buffer_pool_boost;
    rep.auction_recovery_pct = clamp_dmp(rec, 0.35, 0.98);
    rep.auctions_cleared = (rep.auction_recovery_pct >= 0.55) ? 6 : 4;
    double jun = juniorization_penalty_factor(rep.auctions_cleared, 6);
    rep.non_default_member_penalty = residual_after_hedge * (1.0 - rep.auction_recovery_pct) * jun;

    if (rep.auction_recovery_pct < 0.52) {
        rep.tear_up_triggered = 1;
        rep.tear_up_notional = residual_after_hedge * (1.0 - rep.auction_recovery_pct);
    }
    return rep;
}
