#ifndef IRIAI_MODEL_H
#define IRIAI_MODEL_H

#include "pairs.h"
#include "registry.h"
#include "scenarios.h"
#include <stdint.h>

typedef struct {
    int scenario_id;
    int tick;
    int src_ent;
    int dst_ent;
    uint8_t route_kind;
    int64_t harvested_wood;
    int64_t poached_wood;
    int64_t supplied_fuel;
    int64_t deferred_fuel;
} IriaiTraceRecord;

typedef struct {
    IriaiScenarioSpec spec;

    // Wood biomass ledger
    int64_t init_standing_wood_unit;
    int64_t regrown_wood_unit;
    int64_t harvested_wood_unit;
    int64_t poached_lost_wood_unit;
    int64_t final_standing_wood_unit;

    // Fuel order ledger
    int64_t init_unmet_fuel_unit;
    int64_t requested_fuel_unit;
    int64_t supplied_fuel_unit;
    int64_t deferred_fuel_unit;
    int64_t final_unmet_fuel_unit;

    // Ranger & replant slot ledger
    int64_t init_free_slot_unit;
    int64_t opened_slot_unit;
    int64_t used_slot_unit;
    int64_t idle_lost_slot_unit;
    int64_t final_free_slot_unit;

    // Domain metrics
    double canopy_depletion_peak_ratio;
    double permit_wait_tick;
    double hearth_wait_tick;
    double patrol_wait_tick;
    int64_t no_show_idle_slot_unit;
    int64_t offseason_idle_slot_unit;
    double watershed_risk_ratio;
    double fuel_access_gap_ratio;
    double median_recovery_tick;
    double pair_coupling_score;

    // All-pairs bitmap audit
    int64_t expected_pairs;
    int64_t observed_pairs;
    int64_t missing_pairs;
    int64_t self_pairs;

    int wood_ledger_ok;
    int fuel_ledger_ok;
    int slot_ledger_ok;
} IriaiScenarioResult;

IriaiScenarioResult iriai_run_scenario(
    const IriaiRegistry* reg,
    IriaiWorkerScratch* ws,
    const IriaiScenarioSpec* sc,
    IriaiTraceRecord* trace_buf,
    int* trace_len,
    int max_traces
);

void iriai_run_parallel(
    const IriaiRegistry* reg,
    const IriaiScenarioSpec* specs,
    IriaiScenarioResult* results,
    int n_specs,
    int workers
);

#endif
