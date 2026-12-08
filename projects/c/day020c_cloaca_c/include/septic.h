#ifndef CLOACA_SEPTIC_H
#define CLOACA_SEPTIC_H

#include "ecosystems.h"
#include "registry.h"
#include "rng.h"
#include "scenarios.h"

typedef struct {
    int eco_id;
    int cluster_id;
    int septic_capacity;
    int stored_waste;
    int init_stored_waste;
    int generated_waste;
    int treated_waste;
    int overflow_waste;
    int internal_xfer_in;
    int internal_xfer_out;
    double desludge_wait_ticks;
    double alley_wait_ticks;
    double peak_fill_ratio;
} cl_septic_state_t;

void cl_init_septic_state(cl_septic_state_t *s, int e, const cl_registry_t *reg, cl_capacity_t cap, cl_policy_t pol);
int cl_waste_ledger_residual(const cl_septic_state_t *s);
double cl_dispatch_priority(cl_rule_t rule, const cl_septic_state_t *s, double flood_risk, int free_slots, cl_policy_t pol);
double cl_compute_waste_load(int t, int e, const cl_eco_profile_t *prof, cl_load_regime_t load, cl_disruption_t dis, cl_policy_t pol);

void accumulate_and_desludge_septic(
    cl_xoshiro256pp_t *g,
    int t,
    const cl_eco_profile_t profs[CL_NUM_ECOSYSTEMS],
    cl_septic_state_t states[CL_NUM_ECOSYSTEMS],
    const double flood_risk[CL_NUM_ECOSYSTEMS],
    const int crew_avail[CL_NUM_ECOSYSTEMS],
    const cl_scenario_spec_t *sc,
    int desludged_out[CL_NUM_ECOSYSTEMS]
);

#endif
