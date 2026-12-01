#include "bilateral_limits.h"

#include <math.h>
#include <string.h>

static double clamp_lim(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double effective_bilateral_cap(const NgEcoRule *r1, const NgEcoRule *r2,
                                      const NgContractRule *mr, const NgPolicySpec *ps) {
    double cap = (r1->exposure_limit_bps + r2->exposure_limit_bps) * 0.5 / 10000.0;
    cap *= (1.0 - 0.30 * ps->exposure_strictness - 0.15 * mr->rejection_strictness);
    if (r1->category == r2->category && ps->exposure_strictness > 0.20) {
        cap *= 0.92;
    }
    return clamp_lim(cap, 0.20, 1.00);
}

static double pair_credit_demand(const NgEcoRule *r2, const NgDisruptionProfile *dp) {
    return (0.45 + 0.12 * (double)r2->collateral_tier) * (1.0 + (1.0 - dp->liquidity_shock) * 0.65);
}

NgBilateralLimitReport ng_bilateral_limits_audit(const NgRegistry *reg, const NgModelTables *mt,
                                                 int d, int m, int p) {
    NgBilateralLimitReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double throttled = 0.0;
    double total_dem = 0.0;

    for (int e1 = 0; e1 < NG_NUM_ECOSYSTEMS; ++e1) {
        const NgEcoRule *r1 = &reg->ecosystems[e1];
        for (int e2 = 0; e2 < NG_NUM_ECOSYSTEMS; ++e2) {
            if (e1 == e2) continue;
            const NgEcoRule *r2 = &reg->ecosystems[e2];
            rep.total_pairs_checked++;

            double cap = effective_bilateral_cap(r1, r2, mr, ps);
            double demand = pair_credit_demand(r2, dp);
            double util = (demand / cap) * 100.0;
            if (util > rep.max_utilization_pct) rep.max_utilization_pct = util;
            if (demand > cap) {
                rep.limit_breaches++;
                throttled += (demand - cap);
            }
            total_dem += demand;
        }
    }

    rep.throttled_volume_pct = (total_dem > 1e-9) ? (throttled / total_dem) * 100.0 : 0.0;
    return rep;
}
