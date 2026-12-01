#include "domain_analytics.h"

#include <math.h>

static double clamp01(double v) {
    if (v < 0.0) return 0.0;
    if (v > 1.0) return 1.0;
    return v;
}

static double tier_procyclical_beta(int tier) {
    switch (tier) {
        case 1: return 0.18;
        case 2: return 0.34;
        case 3: return 0.62;
        default: return 0.94;
    }
}

static double compute_fire_sale_discount(double base_hc_bps, double vol_bps, double dampener) {
    double raw = (base_hc_bps * 0.42 + vol_bps * 0.31) / 10000.0;
    double damped = raw * (1.0 - 0.58 * dampener);
    return clamp01(damped);
}

static double compute_cliff_downgrade_add_on(const NgEcoRule *er, int quality_idx, int disruption_idx) {
    double cliff = 0.0;
    if (quality_idx >= 12) {
        cliff += (double)(quality_idx - 11) * 18.0;
    }
    if (disruption_idx == 2 || disruption_idx == 6) {
        cliff += (double)er->collateral_tier * 35.0;
    }
    if (er->collateral_tier == 3 && quality_idx >= 10) {
        cliff += 85.0;
    }
    return cliff;
}

static double compute_liquidity_discount_bps(int tenor_days, double rtgs_dep, double shock) {
    double tenor_fac = log1p((double)tenor_days) / log1p(3650.0);
    double stress_fac = 1.0 + (1.0 - shock) * 1.8;
    return (40.0 + 180.0 * tenor_fac) * (1.0 - 0.25 * rtgs_dep) * stress_fac;
}

static double compute_wrong_way_addon_bps(NgEcoCategory cat, int disruption_idx) {
    if (disruption_idx == 6 && cat == NG_ECO_TIER_SOVEREIGN) return 140.0;
    if (disruption_idx == 1 && cat == NG_ECO_TIER_MONEY_MKT) return 110.0;
    if (disruption_idx == 8 && cat == NG_ECO_TIER_CAPITAL_MKT) return 165.0;
    if (disruption_idx == 9) return 125.0;
    return 25.0;
}

static double compute_haircut_floor_bps(int tier, const NgPolicySpec *ps) {
    double base_floor = 0.0;
    switch (tier) {
        case 1: base_floor = 50.0; break;
        case 2: base_floor = 180.0; break;
        case 3: base_floor = 480.0; break;
        default: base_floor = 1100.0; break;
    }
    return base_floor * (1.0 + 0.30 * ps->haircut_cap_dampener);
}

static double evaluate_eco_haircut_components(const NgEcoRule *er, const NgDisruptionProfile *dp,
                                              const NgQualityRegime *qr, const NgPolicySpec *ps,
                                              int d, int q, double *out_fs, double *out_cliff) {
    double eff_hc = ng_eco_effective_haircut_bps(er, q, d) + dp->haircut_shock_bps * 0.45;
    double beta = tier_procyclical_beta(er->collateral_tier);
    eff_hc *= (1.0 + beta * (1.0 - dp->liquidity_shock));

    double cliff = compute_cliff_downgrade_add_on(er, q, d);
    double liq_disc = compute_liquidity_discount_bps(er->tenor_days, er->rtgs_dependency, dp->liquidity_shock);
    double wwr = compute_wrong_way_addon_bps(er->category, d);

    double gross_hc = eff_hc + cliff * 0.40 + liq_disc * 0.20 + wwr * 0.25;
    double damped_hc = gross_hc * (1.0 - 0.52 * ps->haircut_cap_dampener - 0.28 * ps->collateral_upgrade);
    double floor_hc = compute_haircut_floor_bps(er->collateral_tier, ps);
    if (damped_hc < floor_hc * 0.25) damped_hc = floor_hc * 0.25;
    if (damped_hc < 15.0) damped_hc = 15.0;

    if (out_fs) *out_fs = compute_fire_sale_discount(damped_hc, qr->volatility_bps, ps->haircut_cap_dampener);
    if (out_cliff) *out_cliff = cliff;
    return damped_hc;
}

NgDomainMetric ng_analyze_collateral_haircut(const NgRegistry *reg, const NgModelTables *mt, int d, int q, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgQualityRegime *qr = &mt->qualities[q];
    const NgPolicySpec *ps = &mt->policies[p];

    double sum_hc = 0.0;
    double sum_firesale = 0.0;
    double sum_cliff = 0.0;
    double tier_sum[4] = {0.0, 0.0, 0.0, 0.0};
    int tier_cnt[4] = {0, 0, 0, 0};

    for (int e = 0; e < NG_NUM_ECOSYSTEMS; ++e) {
        const NgEcoRule *er = &reg->ecosystems[e];
        double fs = 0.0;
        double cliff = 0.0;
        double hc = evaluate_eco_haircut_components(er, dp, qr, ps, d, q, &fs, &cliff);

        sum_hc += hc;
        sum_firesale += fs;
        sum_cliff += cliff;

        int t_idx = er->collateral_tier - 1;
        if (t_idx < 0) t_idx = 0;
        if (t_idx > 3) t_idx = 3;
        tier_sum[t_idx] += hc;
        tier_cnt[t_idx]++;
    }

    double avg_hc = sum_hc / (double)NG_NUM_ECOSYSTEMS;
    double avg_fs = sum_firesale / (double)NG_NUM_ECOSYSTEMS;
    double avg_cliff = sum_cliff / (double)NG_NUM_ECOSYSTEMS;
    double tier1_avg = (tier_cnt[0] > 0) ? (tier_sum[0] / (double)tier_cnt[0]) : 0.0;
    double tier4_avg = (tier_cnt[3] > 0) ? (tier_sum[3] / (double)tier_cnt[3]) : tier1_avg;
    double spread_ratio = (tier4_avg + 1.0) / (tier1_avg + 1.0);

    out.metric_a = avg_hc;
    out.metric_b = avg_fs;
    out.metric_c = spread_ratio + avg_cliff * 0.001;
    out.stress_score = clamp01(avg_hc / 4500.0 + avg_fs * 0.45);
    out.passed = (isfinite(avg_hc) && isfinite(avg_fs) && tier4_avg >= tier1_avg && avg_hc > 0.0) ? 1 : 0;
    return out;
}
