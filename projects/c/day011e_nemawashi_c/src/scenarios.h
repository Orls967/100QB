#ifndef DAY011E_SCENARIOS_H
#define DAY011E_SCENARIOS_H

#include "config.h"
#include "pairs.h"
#include <stdint.h>

typedef struct {
    uint32_t sc_id;
    int dis_id;
    int qual_id;
    int cost_id;
    int cap_id;
    int cont_id;
    int pol_id;
} ScenarioJob;

typedef struct {
    int policy_id;
    const char *policy_code;
    int n_evals;
    double mean_align_ratio;
    double ci95_half_width;
    double crn_diff_vs_ctrl;
    double crn_diff_se;
    double crn_diff_ci95;
    double crn_t_stat;
    int significant_ge_3se;
} PolicyCRNSummary;

typedef struct {
    int num_sentinels;
    int reps;
    int total_evals;
    PolicyCRNSummary pols[NUM_POLICY];
} CRNStudyResult;

int build_factorial_jobs(ScenarioJob *out, int small_mode);
void run_factorial_pthreads(
    const AllPairsTables *tables,
    const ScenarioJob *jobs,
    int n_jobs,
    int workers,
    ScenarioResult *out_results,
    uint64_t *out_combined_hash
);
uint64_t hash_worker_run(const AllPairsTables *tables, int workers, int small_mode);
CRNStudyResult run_crn_sentinel_study(const AllPairsTables *tables, int workers);

#endif
