#include "margin_procyclicality.h"

#include <math.h>
#include <string.h>

static double clamp_m(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

double ng_margin_mpor_scale(int tenor_days, int mpor_days) {
    int eff = (mpor_days < 1) ? 1 : ((mpor_days > 10) ? 10 : mpor_days);
    double root = sqrt((double)eff);
    double tenor_adj = (tenor_days <= 7) ? 0.88 : ((tenor_days >= 365) ? 1.18 : 1.0);
    return root * tenor_adj;
}

double ng_margin_apc_buffer_apply(double stressed_im, double calm_im, double buffer_pct) {
    double floor_val = calm_im * (1.0 + buffer_pct);
    if (stressed_im <= floor_val) return floor_val;
    double excess = stressed_im - floor_val;
    return floor_val + excess * (1.0 - clamp_m(buffer_pct, 0.0, 0.50));
}

static double compute_segment_calm_im(const NgEcoRule *er, const NgContractRule *mr) {
    double base = 100.0 * er->liquidity_scale * mr->margin_buffer_req;
    double tier_mult = 0.75 + 0.22 * (double)er->collateral_tier;
    double mpor = ng_margin_mpor_scale(er->tenor_days, 2);
    return base * tier_mult * (mpor * 0.45);
}

static double compute_segment_stressed_im(const NgEcoRule *er, const NgDisruptionProfile *dp,
                                          const NgQualityRegime *qr, const NgContractRule *mr,
                                          const NgPolicySpec *ps) {
    double calm = compute_segment_calm_im(er, mr);
    double vol_shock = 1.0 + (qr->volatility_bps / 2000.0) + (1.0 - dp->liquidity_shock) * 1.45;
    if (dp->id == 3) vol_shock *= 1.35;
    double damp = 1.0 - 0.38 * ps->haircut_cap_dampener - 0.22 * ps->buffer_pool_boost;
    damp = clamp_m(damp, 0.35, 1.0);
    return calm * vol_shock * damp;
}

static double simulate_lookback_im(double calm_im, double stressed_im, int window_days, double stress_weight) {
    double w_s = clamp_m(stress_weight, 0.10, 0.50);
    double w_c = 1.0 - w_s;
    double decay = exp(-(double)window_days / 365.0);
    return calm_im * (w_c + 0.1 * decay) + stressed_im * w_s;
}

NgMarginProcyclicalReport ng_margin_procyclicality_eval(const NgRegistry *reg, const NgModelTables *mt,
                                                        int d, int q, int m, int p) {
    NgMarginProcyclicalReport rep;
    memset(&rep, 0, sizeof(rep));

    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double sum_calm = 0.0;
    double sum_raw = 0.0;
    double sum_floor = 0.0;
    double sum_buf = 0.0;
    double sum_lb = 0.0;
    double sum_mpor = 0.0;

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double calm = compute_segment_calm_im(er, mr);
        double stressed = compute_segment_stressed_im(er, dp, qr, mr, ps);

        double floored = fmax(stressed, calm * 1.25);
        double buffered = ng_margin_apc_buffer_apply(stressed, calm, 0.25 + 0.15 * ps->buffer_pool_boost);
        double lookback = simulate_lookback_im(calm, stressed, 250, 0.25);
        double mpor10 = ng_margin_mpor_scale(er->tenor_days, 10);

        if (stressed > calm * 2.20) rep.apc_breaches++;

        sum_calm += calm;
        sum_raw += stressed;
        sum_floor += floored;
        sum_buf += buffered;
        sum_lb += lookback;
        sum_mpor += mpor10;
    }

    rep.raw_im = sum_raw / (double)NG_NUM_ECOSYSTEMS;
    rep.apc_floored_im = sum_floor / (double)NG_NUM_ECOSYSTEMS;
    rep.apc_buffered_im = sum_buf / (double)NG_NUM_ECOSYSTEMS;
    rep.apc_lookback_im = sum_lb / (double)NG_NUM_ECOSYSTEMS;
    rep.mpor_10d_factor = sum_mpor / (double)NG_NUM_ECOSYSTEMS;
    rep.peak_to_trough_ratio = (sum_calm > 1e-9) ? (sum_raw / sum_calm) : 1.0;
    rep.margin_call_surge_pct = (sum_calm > 1e-9) ? ((sum_raw - sum_calm) / sum_calm) * 100.0 : 0.0;
    return rep;
}
