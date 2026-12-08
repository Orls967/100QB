#include "pairs.h"
#include "rng.h"

#include <stdlib.h>
#include <string.h>

cl_worker_scratch_t *cl_alloc_worker_scratch(const cl_registry_t *reg) {
    cl_worker_scratch_t *ws = (cl_worker_scratch_t *)calloc(1, sizeof(cl_worker_scratch_t));
    if (!ws) return NULL;
    for (int i = 0; i < CL_NUM_ENTITIES; ++i) {
        const cl_entity_t *e = &reg->entities[i];
        ws->eco_id[i] = e->ecosystem_id;
        ws->septic_load_init[i] = e->septic_load_init;
        ws->drain_cap[i] = e->drain_cap;
        ws->water_quality[i] = e->water_quality;
        ws->flood_elev[i] = e->flood_elev;
        ws->alley_density[i] = e->alley_density;
    }
    for (int k = 0; k < CL_NUM_ECOSYSTEMS * CL_NUM_ECOSYSTEMS; ++k) {
        ws->eco_graph[k] = (uint8_t)reg->eco_graph[k];
    }
    cl_build_profiles(reg, ws->profiles);
    return ws;
}

void cl_free_worker_scratch(cl_worker_scratch_t *ws) {
    free(ws);
}

cl_pair_audit_t evaluate_all_pairs(cl_worker_scratch_t *ws, int scenario_id, int hole_i, int hole_j) {
    memset(ws->visited, 0, sizeof(ws->visited));

    cl_pair_audit_t res;
    memset(&res, 0, sizeof(res));
    res.expected_pairs = CL_DIRECTED_PAIRS;

    const int n = CL_NUM_ENTITIES;
    const uint64_t sc_u = (uint64_t)scenario_id;
    static const double kEdgeWeights[6] = {0.04, 1.00, 0.88, 0.92, 0.82, 0.36};

    const int *eco_id = ws->eco_id;
    const double *sep = ws->septic_load_init;
    const double *drn = ws->drain_cap;
    const double *wql = ws->water_quality;
    const double *elv = ws->flood_elev;
    const double *aly = ws->alley_density;
    const uint8_t *graph = ws->eco_graph;
    uint64_t *visited = ws->visited;

    double score_sum = 0.0;
    int observed = 0;

    for (int i = 0; i < n; ++i) {
        const int ei = eco_id[i];
        const double si = sep[i];
        const double di = drn[i];
        const double wi = wql[i];
        const double fi = elv[i];
        const double ai = aly[i];
        const int row_base = i * n;
        const int g_row = ei * CL_NUM_ECOSYSTEMS;

        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            if (i == hole_i && j == hole_j) continue;

            const int idx = row_base + j;
            visited[idx >> 6] |= (UINT64_C(1) << (idx & 63));
            ++observed;

            const int ej = eco_id[j];
            const uint8_t kind = graph[g_row + ej];
            res.route_counts[kind]++;

            const double noise = cl_pair_noise((uint64_t)i, (uint64_t)j, sc_u);
            const double attr = (si * drn[j] + di * sep[j]) * 0.01 +
                                (wi * wql[j]) * 0.25 +
                                (fi - elv[j]) * 0.15 +
                                (ai + aly[j]) * 0.08;
            score_sum += kEdgeWeights[kind] * attr + 0.02 * noise;
        }
    }

    int missing = 0;
    int self_pairs = 0;
    for (int i = 0; i < n; ++i) {
        const int row_base = i * n;
        const int diag_idx = row_base + i;
        if ((visited[diag_idx >> 6] & (UINT64_C(1) << (diag_idx & 63))) != 0ULL) {
            ++self_pairs;
        }
        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            const int idx = row_base + j;
            if ((visited[idx >> 6] & (UINT64_C(1) << (idx & 63))) == 0ULL) {
                ++missing;
            }
        }
    }

    res.observed_pairs = observed;
    res.missing_pairs = missing;
    res.self_pairs = self_pairs;
    res.score_sum = score_sum;
    return res;
}
