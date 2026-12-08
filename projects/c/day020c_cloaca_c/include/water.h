#ifndef CLOACA_WATER_H
#define CLOACA_WATER_H

#include "ecosystems.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"

typedef struct {
    int eco_id;
    int cluster_id;
    int water_capacity;
    int water_stock;
    int init_water_stock;
    int supplied_water;
    int dispensed_water;
    int contaminated_lost_water;
    int unmet_water_demand;
} cl_water_state_t;

void cl_init_water_state(cl_water_state_t *w, int e, const cl_registry_t *reg, cl_capacity_t cap);
int cl_water_ledger_residual(const cl_water_state_t *w);

void allocate_water_supply(
    cl_xoshiro256pp_t *g,
    int t,
    const cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS],
    cl_water_state_t states[CL_NUM_ECOSYSTEMS],
    const double flood_risk[CL_NUM_ECOSYSTEMS],
    const cl_scenario_spec_t *sc
);

#endif
