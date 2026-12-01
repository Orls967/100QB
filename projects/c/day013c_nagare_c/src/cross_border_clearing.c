#include "cross_border_clearing.h"

#include <math.h>
#include <string.h>

static double clamp_cb(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double compute_ringfence_trap_fraction(int m, const NgPolicySpec *ps) {
    double base = (m == 3) ? 0.24 : 0.08;
    double raw = base + ps->exposure_strictness * 0.14 - ps->fx_swap_bridge * 0.10;
    return clamp_cb(raw, 0.02, 0.45);
}

static double compute_timezone_overlap(const NgPolicySpec *ps, const NgDisruptionProfile *dp) {
    double base = 4.5 + 3.5 * ps->latency_relief;
    double drag = dp->rtgs_congestion * 1.2;
    return clamp_cb(base - drag, 2.0, 9.5);
}

static double compute_isda_stay_coverage(const NgContractRule *mr, const NgPolicySpec *ps) {
    double raw = 0.55 + mr->netting_boost * 0.45 + ps->buffer_pool_boost * 0.25;
    return clamp_cb(raw, 0.40, 0.98);
}

NgCrossBorderReport ng_cross_border_clearing_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                  int d, int m, int p) {
    NgCrossBorderReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double total_liq = 0.0;
    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) total_liq += 100.0 * reg->ecosystems[e].liquidity_scale;

    double trap_frac = compute_ringfence_trap_fraction(m, ps);
    rep.ringfence_trapped_liq = total_liq * trap_frac;
    rep.pooling_efficiency = clamp_cb(1.0 - trap_frac - (1.0 - dp->liquidity_shock) * 0.25, 0.20, 0.98);
    rep.timezone_overlap_hours = compute_timezone_overlap(ps, dp);
    rep.resolution_stay_coverage = compute_isda_stay_coverage(mr, ps);
    return rep;
}
