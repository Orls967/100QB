#include "domain_analytics.h"

#include <math.h>

static double clamp_cm(double v, double lo, double hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static double member_concentration_addon(const NgEcoRule *er, int d) {
    double base = (er->category == NG_ECO_TIER_INFRA_CLEARING) ? 0.18 : 0.08;
    if (d == 3 || d == 8 || d == 9) base *= 1.45;
    return base * (1.0 - er->netting_affinity * 0.4);
}

static double intraday_vm_passthrough_efficiency(const NgContractRule *mr, const NgPolicySpec *ps) {
    double eff = 0.55 + mr->netting_boost * 0.65 + ps->latency_relief * 0.35;
    return clamp_cm(eff, 0.30, 0.98);
}

static double default_fund_sizing_ratio(const NgEcoRule *er, const NgDisruptionProfile *dp, const NgPolicySpec *ps) {
    double base = 0.025 + (double)er->collateral_tier * 0.008;
    double stress = 1.0 + (dp->default_mult - 1.0) * 0.45;
    double buf = 1.0 + 0.40 * ps->buffer_pool_boost;
    return clamp_cm(base * stress * buf, 0.015, 0.18);
}

static void evaluate_eco_ccp_margin(const NgEcoRule *er, const NgDisruptionProfile *dp,
                                    const NgContractRule *mr, const NgPolicySpec *ps,
                                    int d, double *out_im, double *out_vm, double *out_wf) {
    double base_im = mr->margin_buffer_req * (0.8 + 0.18 * (double)er->collateral_tier);
    double procyclical = (d == 3 ? 1.65 : 1.0 + (1.0 - dp->liquidity_shock) * 0.85)
                       * (1.0 - 0.35 * ps->haircut_cap_dampener);
    double conc = member_concentration_addon(er, d);
    double im = base_im * procyclical * (1.0 + conc);

    double vm_raw = (er->default_loss_bps / 5000.0) * dp->default_mult * mr->loss_dampener;
    double passthrough = intraday_vm_passthrough_efficiency(mr, ps);
    double vm = vm_raw * (1.15 - 0.25 * passthrough);

    double df_ratio = default_fund_sizing_ratio(er, dp, ps);
    double wf = (im + df_ratio + ps->buffer_pool_boost * 0.18) / (vm + 0.02);

    *out_im = im;
    *out_vm = vm;
    *out_wf = wf;
}

NgDomainMetric ng_analyze_ccp_margin(const NgRegistry *reg, const NgModelTables *mt, int d, int m, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double im_sum = 0.0;
    double vm_sum = 0.0;
    double waterfall_cov = 0.0;

    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        const NgEcoRule *er = &reg->ecosystems[i];
        double im = 0.0, vm = 0.0, wf = 0.0;
        evaluate_eco_ccp_margin(er, dp, mr, ps, d, &im, &vm, &wf);
        im_sum += im;
        vm_sum += vm;
        waterfall_cov += wf;
    }

    out.metric_a = im_sum / (double)NG_NUM_ECOSYSTEMS;
    out.metric_b = vm_sum / (double)NG_NUM_ECOSYSTEMS;
    out.metric_c = waterfall_cov / (double)NG_NUM_ECOSYSTEMS;
    out.stress_score = clamp_cm(out.metric_b / (out.metric_a + 0.05), 0.0, 1.0);
    out.passed = (isfinite(out.metric_a) && isfinite(out.metric_c) && out.metric_c > 0.0) ? 1 : 0;
    return out;
}
