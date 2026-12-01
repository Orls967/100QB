#ifndef DJ_SCENARIOS_H
#define DJ_SCENARIOS_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t sc_id;
    uint16_t dis_id;
    uint16_t qual_id;
    uint16_t tar_id;
    uint16_t cap_id;
    uint16_t con_id;
    uint16_t pol_id;
} DjScenarioJob;

typedef struct {
    uint32_t sc_id;
    uint16_t dis_id;
    uint16_t qual_id;
    uint16_t tar_id;
    uint16_t cap_id;
    uint16_t con_id;
    uint16_t pol_id;
    int64_t vol_offered_kl;
    int64_t vol_utilized_kl;
    int64_t vol_recycled_kl;
    int64_t vol_rejected_kl;
    int64_t vol_lost_kl;
    int64_t vol_stored_kl;
    double utilization_ratio;
    double recycle_ratio;
    double rejection_ratio;
    double loss_ratio;
    double storage_ratio;
    double quality_compliance_ratio;
    double salt_intrusion_idx;
    double crop_failure_idx;
    double upstream_downstream_conflict_idx;
    double conveyance_cost_k;
    double equity_gini;
    double basin_resilience_score;
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_eco_count;
} DjScenarioRow;

typedef struct {
    DjWaterLedger eco_ledger[DJ_NUM_ECOSYSTEMS];
    int64_t eco_qrej_kl[DJ_NUM_ECOSYSTEMS];
    int64_t eco_conflict[DJ_NUM_ECOSYSTEMS];
} DjEcoAgg;

typedef struct {
    uint16_t policy_id;
    const char *policy_name;
    double mean_resilience;
    double ci95;
    double diff_vs_ctrl;
    double t_stat;
    bool ge_3se;
    double mean_salt_idx;
    double salt_diff_vs_ctrl;
    double salt_t_stat;
    bool salt_ge_3se;
} DjCrnPolicyStat;

typedef struct {
    uint32_t n_sentinels;
    DjCrnPolicyStat policies[DJ_NUM_POLICIES];
    double up_qrej_mean;
    double down_qrej_mean;
    double grad_diff;
    double grad_t_stat;
    bool grad_ge_3se;
} DjCrnSummary;

typedef struct {
    uint32_t n_pairs;
    double mean_low;
    double mean_high;
    double mean_shift;
    double t_stat;
    bool ge_3se;
} DjQualitySensitivity;

uint32_t dj_build_factorial_jobs(DjScenarioJob *jobs, bool small_mode);

bool dj_run_factorial_workers(const DjRegistry *reg,
                              const DjPairTable *pt,
                              const DjScenarioJob *jobs,
                              uint32_t n_jobs,
                              int workers,
                              DjScenarioRow *rows,
                              DjEcoAgg *eco_agg,
                              uint64_t *total_loop_allocs);

uint64_t dj_hash_scenario_rows(const DjScenarioRow *rows, uint32_t n_rows);

bool dj_run_crn_sentinel_study(const DjRegistry *reg,
                               const DjPairTable *pt,
                               DjCrnSummary *out);

bool dj_run_quality_sensitivity_study(const DjRegistry *reg,
                                      const DjPairTable *pt,
                                      DjQualitySensitivity *out);

#endif /* DJ_SCENARIOS_H */
