#include "fx_swap_basis.h"

#include <math.h>
#include <string.h>

static double clamp_fx(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double cip_basis_from_funding(const NgFundingRegime *fr, const NgDisruptionProfile *dp, int tenor_days) {
    double tenor_fac = log1p((double)tenor_days) / log1p(365.0);
    double base = (dp->id == 5 ? 185.0 : 28.0) + fr->spread_bps * 0.16;
    double stress = (1.0 - dp->liquidity_shock) * 120.0;
    return (base + stress) * (0.75 + 0.35 * tenor_fac);
}

static double swap_line_auction_allocation(double raw_dev_bps, const NgPolicySpec *ps) {
    double demand = clamp_fx(raw_dev_bps / 260.0, 0.05, 1.0);
    double supply = 0.20 + 0.75 * ps->fx_swap_bridge;
    return clamp_fx(demand * supply, 0.0, 1.0);
}

static double pvp_settlement_probability(double eff_cip_bps, const NgEcoRule *er, const NgPolicySpec *ps) {
    double base = 0.78 + 0.18 * ps->fx_swap_bridge - (eff_cip_bps / 1600.0);
    double rtgs_adj = (er->rtgs_dependency > 0.75) ? 0.04 : -0.02;
    return clamp_fx(base + rtgs_adj, 0.35, 0.99);
}

static double compute_herstatt_window_risk(const NgEcoRule *er, double pvp_ratio, const NgDisruptionProfile *dp) {
    double vol = 100.0 * er->liquidity_scale;
    double tz_overlap_gap = 1.0 - clamp_fx(er->netting_affinity, 0.2, 0.9);
    double mult = 1.0 + dp->rtgs_congestion * 0.45 + tz_overlap_gap * 0.25;
    return vol * (1.0 - pvp_ratio) * mult;
}

static double evaluate_cross_currency_pair(const NgEcoRule *a, const NgEcoRule *b,
                                           const NgDisruptionProfile *dp, const NgFundingRegime *fr,
                                           const NgPolicySpec *ps, double *out_cip) {
    int avg_tenor = (a->tenor_days + b->tenor_days) / 2;
    double raw_dev = cip_basis_from_funding(fr, dp, avg_tenor);
    double eff_dev = raw_dev * (1.0 - 0.58 * ps->fx_swap_bridge);
    if (out_cip) *out_cip = eff_dev;
    return pvp_settlement_probability(eff_dev, a, ps);
}

NgFxSwapReport ng_fx_swap_basis_eval(const NgRegistry *reg, const NgModelTables *mt, int d, int f, int p) {
    NgFxSwapReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgPolicySpec *ps = &mt->policies[p];

    double raw_dev = (d == 5 ? 185.0 : 28.0) + fr->spread_bps * 0.16 + (1.0 - dp->liquidity_shock) * 120.0;
    rep.cip_deviation_bps = raw_dev * (1.0 - 0.58 * ps->fx_swap_bridge);
    rep.swap_line_utilization = swap_line_auction_allocation(raw_dev, ps);

    double sum_pvp = 0.0;
    double sum_cip = 0.0;
    double sum_herstatt = 0.0;
    int pairs = 0;

    for (int e1 = 13; e1 <= 15; ++e1) {
        for (int e2 = 13; e2 <= 15; ++e2) {
            double pair_cip = 0.0;
            double pvp = evaluate_cross_currency_pair(&reg->ecosystems[e1], &reg->ecosystems[e2],
                                                      dp, fr, ps, &pair_cip);
            sum_pvp += pvp;
            sum_cip += pair_cip;
            sum_herstatt += compute_herstatt_window_risk(&reg->ecosystems[e1], pvp, dp);
            pairs++;
        }
    }

    if (pairs > 0) {
        rep.pvp_settled_ratio = sum_pvp / (double)pairs;
        rep.cip_deviation_bps = 0.5 * rep.cip_deviation_bps + 0.5 * (sum_cip / (double)pairs);
        rep.herstatt_exposure = sum_herstatt / (double)pairs;
    }
    return rep;
}
