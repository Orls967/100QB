#include "grid_extensions.h"

#include <math.h>
#include <string.h>

typedef struct {
    int bus_id;
    int has_pmu;
    int observed;
    double latency_ms;
    double auth_strength;
} CyberNode;

static void place_pmu_greedy_observability(CyberNode nodes[PH_NUM_ECOSYSTEMS],
                                           const PhDisruptionProfile *dp,
                                           const PhPolicySpec *ps) {
    for (int i = 0; i < PH_NUM_ECOSYSTEMS; ++i) {
        nodes[i].bus_id = i;
        nodes[i].has_pmu = (i % 3 == 0) ? 1 : 0;
        nodes[i].observed = 0;
        nodes[i].latency_ms = 10.0 + dp->cyber_noise * 75.0;
        nodes[i].auth_strength = 0.78 + 0.18 * ps->interconnector_coord;
    }
    for (int i = 0; i < PH_NUM_ECOSYSTEMS; ++i) {
        if (!nodes[i].has_pmu) continue;
        nodes[i].observed = 1;
        nodes[(i + 1) % PH_NUM_ECOSYSTEMS].observed = 1;
        nodes[(i + PH_NUM_ECOSYSTEMS - 1) % PH_NUM_ECOSYSTEMS].observed = 1;
        nodes[(i + 11) % PH_NUM_ECOSYSTEMS].observed = 1;
    }
}

void ph_grid_cyber_resilience_eval(const PhRegistry *reg, const PhModelTables *mt, int d, int p,
                                   PhCyberResilienceResult *out) {
    memset(out, 0, sizeof(*out));
    const PhDisruptionProfile *dp = &mt->disruptions[d];
    const PhPolicySpec *ps = &mt->policies[p];
    (void)reg;

    CyberNode nodes[PH_NUM_ECOSYSTEMS];
    place_pmu_greedy_observability(nodes, dp, ps);

    int obs_cnt = 0;
    double lat_sum = 0.0;
    double auth_sum = 0.0;
    for (int i = 0; i < PH_NUM_ECOSYSTEMS; ++i) {
        if (nodes[i].observed) obs_cnt++;
        lat_sum += nodes[i].latency_ms;
        auth_sum += nodes[i].auth_strength;
    }

    double obs_pct = (double)obs_cnt / (double)PH_NUM_ECOSYSTEMS * 100.0 *
                     (1.0 - 0.35 * dp->cyber_noise);
    double avg_auth = auth_sum / (double)PH_NUM_ECOSYSTEMS;

    out->pmu_observability_pct = ph_clamp_f64(obs_pct, 35.0, 100.0);
    out->scada_attack_surface = ph_clamp_f64((1.0 - avg_auth) + dp->cyber_noise * 0.65, 0.05, 0.95);
    out->encrypted_latency_ms = lat_sum / (double)PH_NUM_ECOSYSTEMS;
    out->cyber_resilience_score = ph_clamp_f64(
        (out->pmu_observability_pct / 100.0) * 0.55 + (1.0 - out->scada_attack_surface) * 0.45,
        0.10, 0.99);
}
