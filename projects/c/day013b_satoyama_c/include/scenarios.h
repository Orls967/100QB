#ifndef SY_SCENARIOS_H
#define SY_SCENARIOS_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t sc_id;
    uint16_t dis_id;
    uint16_t qual_id;
    uint16_t prc_id;
    uint16_t cap_id;
    uint16_t con_id;
    uint16_t pol_id;
} SyScenarioJob;

typedef struct {
    uint32_t sc_id;
    uint16_t dis_id;
    uint16_t qual_id;
    uint16_t prc_id;
    uint16_t cap_id;
    uint16_t con_id;
    uint16_t pol_id;
    int64_t quota_offered;
    int64_t quota_served;
    int64_t quota_diverted;
    int64_t quota_rejected;
    int64_t quota_noshow;
    int64_t quota_waitlisted;
    double served_ratio;
    double diverted_ratio;
    double overcrowding_idx;
    double eco_damage_idx;
    double resident_conflict_idx;
    double experience_quality;
    double service_cost_k;
    double equity_gini;
    double satoyama_resilience;
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_eco_count;
} SyScenarioRow;

typedef struct {
    SyQuotaLedger eco_ledger[SY_NUM_ECOSYSTEMS];
    int64_t eco_drej_ph[SY_NUM_ECOSYSTEMS];
    int64_t eco_conflict[SY_NUM_ECOSYSTEMS];
} SyEcoAgg;

typedef struct {
    uint16_t policy_id;
    const char *policy_name;
    double mean_resilience;
    double ci95;
    double diff_vs_ctrl;
    double t_stat;
    bool ge_3se;
    double mean_overcrowd;
    double overcrowd_diff;
    double overcrowd_t;
    double mean_served;
    double served_diff;
    double served_t;
} SyCrnPolicyStat;

typedef struct {
    uint32_t n_sentinels;
    SyCrnPolicyStat policies[SY_NUM_POLICIES];
    double offseason_peak_ratio_diff;
    double offseason_t_stat;
    bool offseason_ge_3se;
    double strong_peak_mean;
    double steady_peak_mean;
    double seasonal_diff;
    double seasonal_t_stat;
    bool seasonal_ge_3se;
    double cross_rej_mean;
    double within_rej_mean;
    double cross_diff;
    double cross_t_stat;
    bool cross_ge_3se;
} SyCrnSummary;

typedef struct {
    uint32_t n_pairs;
    double mean_low;
    double mean_high;
    double mean_shift;
    double t_stat;
    bool ge_3se;
} SyQualitySensitivity;

uint32_t sy_build_factorial_jobs(SyScenarioJob *jobs, bool small_mode);

bool sy_run_factorial_workers(const SyRegistry *reg,
                              const SyPairTable *pt,
                              const SyScenarioJob *jobs,
                              uint32_t n_jobs,
                              int workers,
                              SyScenarioRow *rows,
                              SyEcoAgg *eco_agg,
                              uint64_t *total_loop_allocs);

uint64_t sy_hash_scenario_rows(const SyScenarioRow *rows, uint32_t n_rows);

bool sy_run_crn_sentinel_study(const SyRegistry *reg,
                               const SyPairTable *pt,
                               SyCrnSummary *out);

bool sy_run_quality_sensitivity_study(const SyRegistry *reg,
                                      const SyPairTable *pt,
                                      SyQualitySensitivity *out);

#endif /* SY_SCENARIOS_H */
