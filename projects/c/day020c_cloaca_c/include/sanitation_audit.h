#ifndef CLOACA_SANITATION_AUDIT_H
#define CLOACA_SANITATION_AUDIT_H

#include "ecosystems.h"
#include "model.h"
#include "registry.h"
#include "scenarios.h"

typedef struct {
    int cluster_id;
    double septic_utilization;
    double drain_vulnerability;
    double water_contamination_exposure;
    double crew_coverage_ratio;
    int overload_flagged;
} cl_cluster_sanitation_t;

typedef struct {
    cl_disruption_t disruption;
    double expected_overflow_lift_pct;
    double expected_flood_lift_pct;
    double expected_water_loss_pct;
    int structurally_valid;
} cl_disruption_audit_t;

typedef struct {
    int active_policies;
    int pol1_overflow_reduction_ok;
    int pol2_overflow_vs_alley_ok;
    int pol4_flood_vs_dry_ok;
    int pol5_wait_vs_noshow_ok;
    int pol6_alley_priority_ok;
    int pol7_voucher_equity_ok;
} cl_policy_tradeoff_audit_t;

void cl_analyze_cluster_sanitation(
    const cl_registry_t *reg,
    cl_capacity_t cap,
    cl_cluster_sanitation_t out[CL_NUM_CLUSTERS]
);

void cl_verify_disruption_profiles(
    cl_disruption_audit_t out[CL_NUM_DISRUPTIONS]
);

cl_policy_tradeoff_audit_t cl_audit_policy_mechanisms(
    const cl_scenario_result_t *small_results,
    int count
);

double cl_compute_sanitation_resilience_index(
    const cl_cluster_sanitation_t clusters[CL_NUM_CLUSTERS]
);

int cl_verify_family_role_balance(const cl_registry_t *reg);

void cl_compute_rule_fairness_scores(
    const cl_scenario_result_t *results,
    int count,
    double out[CL_NUM_RULES]
);

void cl_compute_load_regime_peaks(
    const cl_eco_profile_t *prof,
    double out[CL_NUM_LOADS]
);

double cl_evaluate_lowland_contamination_ratio(
    const cl_scenario_result_t *results,
    int count
);

int cl_verify_septic_capacity_invariants(const cl_registry_t *reg);
void cl_compute_rain_regime_peaks(cl_rain_regime_t rain, double out[CL_NUM_CLUSTERS]);
double cl_verify_water_quality_thresholds(const cl_registry_t *reg);
double cl_analyze_transfer_station_balance(const cl_registry_t *reg, cl_capacity_t cap);
void cl_compute_crew_utilization_by_cluster(
    const cl_registry_t *reg,
    cl_capacity_t cap,
    double out[CL_NUM_CLUSTERS]
);
int cl_verify_all_rule_dispatch_forms(const cl_registry_t *reg);
double cl_compute_septic_overflow_risk_score(
    const cl_registry_t *reg,
    cl_capacity_t cap,
    cl_load_regime_t load
);
int cl_verify_ecosystem_graph_coverage(const cl_registry_t *reg);
double cl_compute_seasonal_dry_wet_balance(
    const cl_registry_t *reg,
    cl_rain_regime_t rain,
    cl_capacity_t cap
);
double cl_evaluate_voucher_subsidy_gap(
    const cl_scenario_result_t *results,
    int count
);
double cl_compute_pump_failure_impact(
    const cl_registry_t *reg,
    cl_capacity_t cap
);
void cl_compute_ecosystem_health_scores(
    const cl_registry_t *reg,
    cl_capacity_t cap,
    double out[CL_NUM_ECOSYSTEMS]
);
int cl_count_water_contam_links(const cl_registry_t *reg);
double cl_compute_cluster_septic_reserve_ratio(const cl_registry_t *reg, int cluster_id);

#endif
