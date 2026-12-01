#include "treasury_cashflow.h"

#include <math.h>
#include <string.h>

static int tenor_to_bucket(int tenor_days) {
    if (tenor_days <= 1) return 0;
    if (tenor_days <= 7) return 1;
    if (tenor_days <= 30) return 2;
    if (tenor_days <= 90) return 3;
    if (tenor_days <= 180) return 4;
    if (tenor_days <= 365) return 5;
    if (tenor_days <= 1095) return 6;
    return 7;
}

static double compute_bucket_inflow_mult(const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double m = dp->liquidity_shock * (0.92 + 0.25 * ps->repo_backstop + 0.14 * ps->fx_swap_bridge);
    if (m < 0.25) m = 0.25;
    if (m > 1.45) m = 1.45;
    return m;
}

static double compute_bucket_outflow_mult(const NgDisruptionProfile *dp, const NgFundingRegime *fr) {
    double m = 0.88 + (1.0 - dp->liquidity_shock) * 0.48 + (fr->spread_bps / 8000.0);
    if (m < 0.70) m = 0.70;
    if (m > 1.85) m = 1.85;
    return m;
}

static int classify_cfp_trigger(double survival_days) {
    if (survival_days < 7.0) return 3;
    if (survival_days < 30.0) return 2;
    if (survival_days < 90.0) return 1;
    return 0;
}

NgTreasuryLadderReport ng_treasury_cashflow_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                 int d, int f, int p) {
    NgTreasuryLadderReport rep;
    memset(&rep, 0, sizeof(rep));

    static const double kBucketDays[NG_TENOR_BUCKETS] = {1.0, 7.0, 30.0, 90.0, 180.0, 365.0, 1095.0, 3650.0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgFundingRegime *fr = &mt->fundings[f];
    const NgPolicySpec *ps = &mt->policies[p];

    double inflow[NG_TENOR_BUCKETS] = {0};
    double outflow[NG_TENOR_BUCKETS] = {0};
    double in_fac = compute_bucket_inflow_mult(dp, ps);
    double out_fac = compute_bucket_outflow_mult(dp, fr);

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        int b = tenor_to_bucket(er->tenor_days);
        double vol = 100.0 * er->liquidity_scale;
        inflow[b] += vol * in_fac;
        outflow[(b > 0) ? (b - 1) : 0] += vol * out_fac * 0.94;
    }

    double cum = 1200.0 * (1.0 + 0.35 * ps->buffer_pool_boost);
    rep.survival_horizon_days = 3650.0;
    for (int b = 0; b < NG_TENOR_BUCKETS; ++b) {
        rep.net_gap[b] = inflow[b] - outflow[b];
        cum += rep.net_gap[b];
        rep.cumulative_gap[b] = cum;
        if (cum < 0.0 && rep.survival_horizon_days > kBucketDays[b]) {
            rep.survival_horizon_days = kBucketDays[b];
        }
    }

    rep.cfp_level = classify_cfp_trigger(rep.survival_horizon_days);
    return rep;
}
