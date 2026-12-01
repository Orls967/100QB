#include "domain_analytics.h"

#include <math.h>

static double inter_segment_spillover_weight(const NgEcoRule *dst, const NgEcoRule *src) {
    double base = (dst->category == src->category) ? 0.022 : 0.006;
    if (src->category == NG_ECO_TIER_INFRA_CLEARING) base *= 1.45;
    if (dst->collateral_tier >= 3 && src->collateral_tier >= 3) base *= 1.25;
    return base;
}

static double fire_sale_feedback_factor(int d, const NgPolicySpec *ps) {
    double base = (d == 8 || d == 9) ? 0.18 : 0.06;
    double damp = 1.0 - 0.45 * ps->haircut_cap_dampener - 0.25 * ps->repo_backstop;
    if (damp < 0.25) damp = 0.25;
    return base * damp;
}

static void run_contagion_waves(const NgRegistry *reg, const NgDisruptionProfile *dp,
                                const NgPolicySpec *ps, double damp, int rounds,
                                double node_stress[NG_NUM_ECOSYSTEMS]) {
    double wave_stress[NG_NUM_ECOSYSTEMS];
    double fs_fb = fire_sale_feedback_factor(dp->id, ps);

    for (int round = 0; round < rounds; ++round) {
        double avg_sys = 0.0;
        for (int k = 0; k < NG_NUM_ECOSYSTEMS; ++k) avg_sys += node_stress[k];
        avg_sys /= (double)NG_NUM_ECOSYSTEMS;

        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
            double incoming = 0.0;
            for (int j = 0; j < NG_NUM_ECOSYSTEMS; ++j) {
                if (i == j) continue;
                double link = inter_segment_spillover_weight(&reg->ecosystems[i], &reg->ecosystems[j]);
                incoming += node_stress[j] * link * dp->contagion_amp * damp;
            }
            double feedback = avg_sys * fs_fb * (double)reg->ecosystems[i].collateral_tier * 0.25;
            double next = node_stress[i] * 0.72 + incoming + feedback;
            if (next > 1.0) next = 1.0;
            wave_stress[i] = next;
        }
        for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) node_stress[i] = wave_stress[i];
    }
}

NgDomainMetric ng_analyze_contagion_graph(const NgRegistry *reg, const NgModelTables *mt, int d, int p) {
    NgDomainMetric out = {0.0, 0.0, 0.0, 0.0, 0};
    const NgDisruptionProfile *dp = &mt->disruptions[d];
    const NgPolicySpec *ps = &mt->policies[p];

    double node_stress[NG_NUM_ECOSYSTEMS];
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        const NgEcoRule *er = &reg->ecosystems[i];
        double base = (er->default_loss_bps / 1200.0) * dp->default_mult * (1.0 - 0.35 * ps->buffer_pool_boost);
        if (base > 0.95) base = 0.95;
        node_stress[i] = base;
    }

    double damp = 1.0 - 0.30 * ps->netting_boost - 0.25 * ps->repo_backstop - 0.20 * ps->exposure_strictness;
    if (damp < 0.25) damp = 0.25;

    run_contagion_waves(reg, dp, ps, damp, 5, node_stress);

    double sum = 0.0, peak = 0.0;
    int breached = 0;
    for (int i = 0; i < NG_NUM_ECOSYSTEMS; ++i) {
        sum += node_stress[i];
        if (node_stress[i] > peak) peak = node_stress[i];
        if (node_stress[i] > 0.35) breached++;
    }

    out.metric_a = sum / (double)NG_NUM_ECOSYSTEMS;
    out.metric_b = peak;
    out.metric_c = (double)breached / (double)NG_NUM_ECOSYSTEMS;
    out.stress_score = out.metric_a;
    out.passed = (isfinite(out.metric_a) && isfinite(peak) && peak >= out.metric_a) ? 1 : 0;
    return out;
}
