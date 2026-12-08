#ifndef CLOACA_DRAINAGE_H
#define CLOACA_DRAINAGE_H

#include "ecosystems.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"

typedef struct {
    int eco_id;
    int cluster_id;
    int drain_capacity;
    double blockage_ratio;
    double flood_depth;
    double flood_wait_ticks;
    double contamination_risk;
} cl_drain_state_t;

void cl_init_drain_state(cl_drain_state_t *d, int e, const cl_registry_t *reg, cl_capacity_t cap, cl_policy_t pol);
double cl_compute_rainfall(int t, int e, int cluster_id, cl_rain_regime_t rain, cl_disruption_t dis);

void route_drainage_and_flood(
    cl_xoshiro256pp_t *g,
    int t,
    const cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS],
    cl_drain_state_t states[CL_NUM_ECOSYSTEMS],
    const cl_scenario_spec_t *sc,
    double flood_risk_out[CL_NUM_ECOSYSTEMS]
);

#endif
