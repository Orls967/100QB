#ifndef CLOACA_CREWS_H
#define CLOACA_CREWS_H

#include "registry.h"
#include "rng.h"
#include "scenarios.h"

typedef struct {
    int eco_id;
    int cluster_id;
    int base_slots;
    int free_slots;
    int init_free_slots;
    int opened_slots;
    int used_slots;
    int idle_lost_slots;
    int no_show_idle_slots;
    int dryseason_idle_slots;
} cl_crew_state_t;

void cl_init_crew_state(cl_crew_state_t *c, int e, const cl_registry_t *reg, cl_capacity_t cap, cl_policy_t pol);
int cl_slot_ledger_residual(const cl_crew_state_t *c);

void allocate_water_and_crews(
    cl_xoshiro256pp_t *g,
    int t,
    cl_crew_state_t crew_states[CL_NUM_ECOSYSTEMS],
    const int desludged[CL_NUM_ECOSYSTEMS],
    const double flood_risk[CL_NUM_ECOSYSTEMS],
    const cl_scenario_spec_t *sc,
    int crew_avail_out[CL_NUM_ECOSYSTEMS]
);

#endif
