#include "domain_analytics.h"

#include <math.h>

static double intraday_window_multiplier(int window_idx) {
    switch (window_idx) {
        case 0: return 1.15; /* Morning open */
        case 1: return 0.92; /* Midday */
        case 2: return 1.38; /* End-of-day cut-off */
        default: return 1.00;
    }
}

static double sender_limit_throttle(const NgEcoRule *er, const NgPolicySpec *ps) {
    double cap = er->exposure_limit_bps / 10000.0;
    double strict = 1.0 - 0.28 * ps->exposure_strictness;
    double eff = cap * strict;
    if (eff < 0.35) eff = 0.35;
    if (eff > 1.00) eff = 1.00;
    return eff;
}

NgDomainMetric ng_analyze_rtgs_rails(const NgRegistry *reg, const NgModelTables *mt, int d, int k, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgCapacityRegime *kr = &mt->capacities[k];
    const NgPolicySpec *ps = &mt->policies[p];

    double eff_cap = kr->capacity_mult * (1.0 + 0.22 * ps->latency_relief + 0.16 * ps->netting_boost);
    double sum_lat = 0.0;
    double sum_gridlock = 0.0;
    double sum_lsm = 0.0;

    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        const NgEcoRule *er = &reg->ecosystems[i];
        double dep = er->rtgs_dependency;
        double throttle = sender_limit_throttle(er, ps);

        double eco_lat = 0.0, eco_grid = 0.0, eco_lsm = 0.0;
        for (int w = 0; w < 3; ++w) {
            double w_mult = intraday_window_multiplier(w);
            double q_pressure = (dep * w_mult * (0.45 + dp->rtgs_congestion * 1.4)) / (eff_cap * throttle);
            double lsm_saved = q_pressure * (0.28 + 0.35 * ps->netting_boost);
            double net_lat = 1.0 + (q_pressure - lsm_saved * 0.5) * 2.8;
            if (net_lat < 0.4) net_lat = 0.4;
            double gridlock = 1.0 / (1.0 + exp(-(q_pressure - 0.85) * 4.5));
            eco_lat += net_lat;
            eco_grid += gridlock;
            eco_lsm += lsm_saved;
        }
        sum_lat += eco_lat / 3.0;
        sum_gridlock += eco_grid / 3.0;
        sum_lsm += eco_lsm / 3.0;
    }

    out.metric_a = sum_lat / (double)NG_NUM_ECOSYSTEMS;
    out.metric_b = sum_gridlock / (double)NG_NUM_ECOSYSTEMS;
    out.metric_c = sum_lsm / (double)NG_NUM_ECOSYSTEMS;
    out.stress_score = out.metric_b;
    out.passed = (isfinite(out.metric_a) && isfinite(out.metric_b) && out.metric_a > 0.0) ? 1 : 0;
    return out;
}
