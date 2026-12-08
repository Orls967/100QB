#ifndef CLOACA_PAIRS_H
#define CLOACA_PAIRS_H

#include "crews.h"
#include "drainage.h"
#include "ecosystems.h"
#include "registry.h"
#include "septic.h"
#include "water.h"
#include <stdint.h>

#define CL_BITMAP_WORDS ((CL_NUM_ENTITIES * CL_NUM_ENTITIES + 63) / 64)

typedef struct {
    uint64_t visited[CL_BITMAP_WORDS];
    int eco_id[CL_NUM_ENTITIES];
    double septic_load_init[CL_NUM_ENTITIES];
    double drain_cap[CL_NUM_ENTITIES];
    double water_quality[CL_NUM_ENTITIES];
    double flood_elev[CL_NUM_ENTITIES];
    double alley_density[CL_NUM_ENTITIES];
    uint8_t eco_graph[CL_NUM_ECOSYSTEMS * CL_NUM_ECOSYSTEMS];
    cl_eco_profile_t profiles[CL_NUM_ECOSYSTEMS];

    cl_septic_state_t septic_states[CL_NUM_ECOSYSTEMS];
    cl_drain_state_t drain_states[CL_NUM_ECOSYSTEMS];
    cl_water_state_t water_states[CL_NUM_ECOSYSTEMS];
    cl_crew_state_t crew_states[CL_NUM_ECOSYSTEMS];
    double flood_risk[CL_NUM_ECOSYSTEMS];
    int crew_avail[CL_NUM_ECOSYSTEMS];
    int desludged[CL_NUM_ECOSYSTEMS];
} cl_worker_scratch_t;

typedef struct {
    int expected_pairs;
    int observed_pairs;
    int missing_pairs;
    int self_pairs;
    int route_counts[6];
    double score_sum;
} cl_pair_audit_t;

cl_worker_scratch_t *cl_alloc_worker_scratch(const cl_registry_t *reg);
void cl_free_worker_scratch(cl_worker_scratch_t *ws);
cl_pair_audit_t evaluate_all_pairs(cl_worker_scratch_t *ws, int scenario_id, int hole_i, int hole_j);

#endif
