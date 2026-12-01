#include "credit_valuation.h"

#include <math.h>
#include <string.h>

static double clamp_xva(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double csa_threshold_factor(const NgContractRule *mr) {
    double raw = 1.0 - mr->margin_buffer_req * 2.5;
    return clamp_xva(raw, 0.12, 1.0);
}

static double expected_positive_exposure(const NgEcoRule *er, const NgContractRule *mr) {
    double tenor_yr = (double)er->tenor_days / 365.0;
    double epe = csa_threshold_factor(mr) * sqrt(tenor_yr + 0.05);
    if (er->category == NG_ECO_TIER_DERIVATIVES) epe *= 1.15;
    if (er->category == NG_ECO_TIER_SOVEREIGN) epe *= 0.72;
    return clamp_xva(epe, 0.05, 4.50);
}

static double compute_cva_bps(double pd, double epe, const NgContractRule *mr, const NgPolicySpec *ps) {
    double net_rel = 1.0 - 0.25 * ps->netting_boost;
    return pd * epe * 10000.0 * mr->loss_dampener * clamp_xva(net_rel, 0.45, 1.0);
}

static double compute_dva_bps(double cva_bps, const NgEcoRule *er) {
    double own_risk = (er->category == NG_ECO_TIER_SOVEREIGN) ? 0.28 : 0.42;
    return cva_bps * own_risk;
}

static double compute_fva_bps(double epe, const NgFundingRegime *fr, const NgPolicySpec *ps) {
    double backstop_rel = 1.0 - 0.30 * ps->repo_backstop;
    return epe * fr->spread_bps * 0.25 * clamp_xva(backstop_rel, 0.40, 1.0);
}

static double compute_mva_bps(const NgContractRule *mr, const NgFundingRegime *fr, const NgPolicySpec *ps) {
    double damp = 1.0 - 0.22 * ps->haircut_cap_dampener;
    return mr->margin_buffer_req * fr->spread_bps * 0.35 * clamp_xva(damp, 0.45, 1.0);
}

static double compute_kva_bps(double cva_bps, double fva_bps, const NgEcoRule *er) {
    double rw = 0.10 + 0.02 * (double)er->collateral_tier;
    return (cva_bps + fva_bps) * rw;
}

NgXvaReport ng_credit_valuation_eval(const NgRegistry *reg, const NgModelTables *mt,
                                     int d, int f, int m, int p) {
    NgXvaReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double csum = 0.0, dsum = 0.0, fsum = 0.0, msum = 0.0, ksum = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double pd = (er->default_loss_bps / 10000.0) * dp->default_mult;
        double epe = expected_positive_exposure(er, mr);

        double cva = compute_cva_bps(pd, epe, mr, ps);
        double dva = compute_dva_bps(cva, er);
        double fva = compute_fva_bps(epe, fr, ps);
        double mva = compute_mva_bps(mr, fr, ps);
        double kva = compute_kva_bps(cva, fva, er);

        csum += cva;
        dsum += dva;
        fsum += fva;
        msum += mva;
        ksum += kva;
    }

    rep.cva_bps = csum / (double)NG_NUM_ECOSYSTEMS;
    rep.dva_bps = dsum / (double)NG_NUM_ECOSYSTEMS;
    rep.fva_bps = fsum / (double)NG_NUM_ECOSYSTEMS;
    rep.mva_bps = msum / (double)NG_NUM_ECOSYSTEMS;
    rep.kva_bps = ksum / (double)NG_NUM_ECOSYSTEMS;
    rep.total_xva_bps = rep.cva_bps - rep.dva_bps + rep.fva_bps + rep.mva_bps + rep.kva_bps;
    return rep;
}
