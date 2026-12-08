#ifndef CLOACA_MODEL_H
#define CLOACA_MODEL_H

#include "pairs.h"
#include "registry.h"
#include "scenarios.h"

typedef struct {
    int scenario_id;
    cl_disruption_t disruption;
    cl_load_regime_t load;
    cl_rain_regime_t rain;
    cl_capacity_t capacity;
    cl_rule_t rule;
    cl_policy_t policy;

    int treated_waste_unit;
    int overflow_waste_unit;
    int dispensed_water_unit;
    int contaminated_lost_water_unit;
    double septic_fill_peak_ratio;
    double desludge_wait_tick;
    double alley_wait_tick;
    double flood_wait_tick;
    int no_show_idle_slot_unit;
    int dryseason_idle_slot_unit;
    double drain_blockage_ratio;
    double sanitation_access_gap_ratio;
    double median_recovery_tick;
    double pair_interaction_score;

    int waste_ledger_residual;
    int water_ledger_residual;
    int slot_ledger_residual;
    int observed_pairs;
    int missing_pairs;
    int self_pairs;
} cl_scenario_result_t;

typedef struct {
    int scenario_id;
    int tick;
    const char *event;
    int treated;
    int overflow;
    int dispensed;
    int idle_slots;
} cl_trace_record_t;

cl_scenario_result_t cl_run_scenario(
    const cl_registry_t *reg,
    cl_worker_scratch_t *ws,
    const cl_scenario_spec_t *sc,
    int record_trace,
    cl_trace_record_t *trace_buf,
    int *trace_len,
    int trace_cap
);

void cl_run_parallel(
    const cl_registry_t *reg,
    const cl_scenario_spec_t *specs,
    int count,
    int workers,
    cl_scenario_result_t *results_out
);

#endif
