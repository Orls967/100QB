#include "domain_analytics.h"

#include <math.h>

static double bilateral_offset_efficiency(const NgEcoRule *a, const NgEcoRule *b) {
    double tenor_diff = fabs((double)(a->tenor_days - b->tenor_days));
    double tenor_align = exp(-tenor_diff / 420.0);
    return 0.5 * (a->netting_affinity + b->netting_affinity) * (0.60 + 0.40 * tenor_align);
}

static double multilateral_compression_gain(double base_aff, double contract_boost, double policy_boost) {
    double raw = base_aff * 0.42 + contract_boost * 0.36 + policy_boost * 0.44;
    if (raw > 0.88) raw = 0.88;
    if (raw < 0.05) raw = 0.05;
    return raw;
}

static double novation_eligibility_score(const NgEcoRule *a, const NgEcoRule *b, int contract_idx) {
    double base = (contract_idx == 2) ? 0.92 : ((contract_idx == 4) ? 0.84 : 0.62);
    if (a->category == NG_ECO_TIER_DERIVATIVES || b->category == NG_ECO_TIER_DERIVATIVES) {
        base += 0.06;
    }
    if (a->collateral_tier == 4 && b->collateral_tier == 4) {
        base -= 0.14;
    }
    if (base > 0.98) base = 0.98;
    if (base < 0.25) base = 0.25;
    return base;
}

static double cross_currency_netting_haircut(const NgEcoRule *a, const NgEcoRule *b) {
    int fx_a = (a->id >= 13 && a->id <= 15) ? 1 : 0;
    int fx_b = (b->id >= 13 && b->id <= 15) ? 1 : 0;
    if (fx_a && fx_b) return 0.94;
    if (fx_a || fx_b) return 0.88;
    return 1.00;
}

static double compute_cycle_density(const NgRegistry *reg, const NgContractRule *mr, const NgPolicySpec *ps) {
    double sum = 0.0;
    int count = 0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; i += 2) {
        int j = (i + 3) % NG_NUM_ECOSYSTEMS;
        int k = (i + 7) % NG_NUM_ECOSYSTEMS;
        double e12 = bilateral_offset_efficiency(&reg->ecosystems[i], &reg->ecosystems[j]);
        double e23 = bilateral_offset_efficiency(&reg->ecosystems[j], &reg->ecosystems[k]);
        double e31 = bilateral_offset_efficiency(&reg->ecosystems[k], &reg->ecosystems[i]);
        double tri = cbrt(e12 * e23 * e31);
        sum += multilateral_compression_gain(tri, mr->netting_boost, ps->netting_boost);
        count++;
    }
    return (count > 0) ? (sum / (double)count) : 0.0;
}

NgDomainMetric ng_analyze_netting_engine(const NgRegistry *reg, const NgModelTables *mt, int m, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgContractRule *mr = &mt->contracts[m];
    const NgPolicySpec *ps = &mt->policies[p];

    double sum_bilat = 0.0;
    double sum_multi = 0.0;
    double sum_nov = 0.0;
    int pairs = 0;

    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
            if (i == j) continue;
            double bilat = bilateral_offset_efficiency(&reg->ecosystems[i], &reg->ecosystems[j]);
            double fx_adj = cross_currency_netting_haircut(&reg->ecosystems[i], &reg->ecosystems[j]);
            double nov = novation_eligibility_score(&reg->ecosystems[i], &reg->ecosystems[j], m);
            double multi = multilateral_compression_gain(bilat * fx_adj, mr->netting_boost, ps->netting_boost);
            sum_bilat += bilat;
            sum_multi += multi;
            sum_nov += nov;
            pairs++;
        }
    }

    double avg_bilat = (pairs > 0) ? (sum_bilat / (double)pairs) : 0.0;
    double avg_multi = (pairs > 0) ? (sum_multi / (double)pairs) : 0.0;
    double avg_nov = (pairs > 0) ? (sum_nov / (double)pairs) : 0.0;
    double cyc = compute_cycle_density(reg, mr, ps);
    double gross_to_net = (1.0 - avg_multi > 0.08) ? (1.0 / (1.0 - avg_multi)) : 12.5;

    out.metric_a = avg_bilat;
    out.metric_b = avg_multi * 0.85 + cyc * 0.15;
    out.metric_c = gross_to_net * (0.90 + 0.10 * avg_nov);
    out.stress_score = 1.0 - avg_multi;
    out.passed = (isfinite(avg_bilat) && isfinite(avg_multi) && gross_to_net >= 1.0 && avg_multi > 0.0) ? 1 : 0;
    return out;
}
