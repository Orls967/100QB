#ifndef IRIAI_AUDIT_H
#define IRIAI_AUDIT_H

#include "model.h"
#include "registry.h"
#include "stages.h"

typedef struct {
    int logical_lines;
    int total_lines;
    int logic_lines_total;
    int logic_lines_catalog;
    int logic_lines_non_catalog;
} IriaiLineCounts;

typedef struct {
    int64_t expected_pairs;
    int64_t observed_pairs;
    int64_t missing_pairs;
    int64_t self_pairs;
    int pair_failures;
    int ledger_failures;
    int non_finite_count;
    int out_of_bounds_count;
    int constant_columns;
    int loop_allocs;
    int hole_neg_ctrl_ok;
    int sensitivity_pair_ok;
} IriaiPairAuditSum;

int iriai_verify_registry(const IriaiRegistry* reg, int* unused_roles, int* min_role_use);
int iriai_check_ecosystem_distinctness(const IriaiRegistry* reg);
int iriai_verify_all_eco_fixtures(const IriaiRegistry* reg);
int iriai_check_cluster_balance(const IriaiRegistry* reg);
int iriai_check_sector_routes(const IriaiRegistry* reg);
int iriai_verify_disruption_schedule(void);
int iriai_verify_cap_profiles(void);
int iriai_verify_ecosystem_sectors(const IriaiRegistry* reg);
int iriai_verify_ledger_invariants(const IriaiScenarioResult* r);
int iriai_verify_metric_bounds(const IriaiScenarioResult* r);
int iriai_verify_stage_groups(const IriaiStage stages[IRIAI_TOTAL_STAGES]);
int iriai_verify_role_families(const IriaiRegistry* reg);
int iriai_verify_entity_ids(const IriaiRegistry* reg);
int iriai_verify_reference_trace(const IriaiTraceRecord* traces, int n_traces);
IriaiPairAuditSum iriai_audit_all_scenarios(
    const IriaiScenarioResult* results,
    int n_results,
    int loop_allocs,
    int hole_ok,
    int sens_ok
);
IriaiLineCounts iriai_count_c_lines(const char* root_dir);

#endif
