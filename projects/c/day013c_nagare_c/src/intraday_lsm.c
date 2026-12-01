#include "intraday_lsm.h"

#include <math.h>
#include <string.h>

static double clamp_lsm(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double bilateral_offset_vol(const NgEcoRule *er, double vol) {
    return vol * clamp_lsm(0.24 + 0.18 * er->netting_affinity, 0.15, 0.55);
}

static double multilateral_offset_vol(double rem, const NgPolicySpec *ps) {
    return rem * clamp_lsm(0.18 + 0.34 * ps->netting_boost, 0.10, 0.65);
}

NgLsmReport ng_intraday_lsm_solve(const NgRegistry *reg, const NgModelTables *mt, int d, int k, int p) {
    NgLsmReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgCapacityRegime *kr = &mt->capacities[k];
    const NgPolicySpec *ps = &mt->policies[p];

    double eff_cap = kr->capacity_mult * (1.0 - dp->rtgs_congestion * 0.55) * (1.0 + 0.25 * ps->latency_relief);
    if (eff_cap < 0.25) eff_cap = 0.25;

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double vol = 100.0 * er->liquidity_scale * er->rtgs_dependency;
        double bilat = bilateral_offset_vol(er, vol);
        double multi = multilateral_offset_vol(vol - bilat, ps);
        double residual = vol - bilat - multi;
        double settled_rtgs = fmin(residual, vol * 0.65 * eff_cap);
        double queued = fmax(0.0, residual - settled_rtgs);

        rep.gross_submitted += vol;
        rep.bilateral_offset += bilat;
        rep.multilateral_offset += multi;
        rep.queued_end_of_day += queued;
    }

    if (rep.gross_submitted > 1e-9) {
        rep.throughput_pct = 1.0 - (rep.queued_end_of_day / rep.gross_submitted);
        rep.gridlock_risk = 1.0 / (1.0 + exp(-(rep.queued_end_of_day / rep.gross_submitted - 0.18) * 12.0));
    }
    return rep;
}
