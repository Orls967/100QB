#ifndef SHAKKEI_SCENARIOS_H
#define SHAKKEI_SCENARIOS_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

#define SH_CRN_REPS 48

typedef struct {
    uint32_t scenario_id;
    uint8_t dis_id;
    uint8_t qual_id;
    uint8_t cost_id;
    uint8_t cap_id;
    uint8_t con_id;
    uint8_t pol_id;
} ShScenarioJob;

typedef struct {
    uint8_t policy_id;
    double mean_licensed;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    bool ge_3se;
    bool is_hampa;
} ShPolicyCrnRow;

typedef struct {
    double mean_low;
    double mean_high;
    double mean_shift;
    double se;
    double t_stat;
    double effect_size;
    bool ge_3se;
    bool is_hampa;
} ShQualitySensReport;

typedef struct {
    const char *id;
    double diff;
    double se;
    double t_stat;
    double effect_size;
    bool passed;
    bool is_hampa;
} ShHypothesisResult;

uint32_t sh_build_factorial_jobs(ShScenarioJob *jobs, uint32_t max_jobs);

bool sh_run_factorial_workers(const ShRegistry *reg, const ShPairTable *pt,
                              const ShScenarioJob *jobs, uint32_t n_jobs,
                              int workers, uint32_t rep_id,
                              ShScenarioResult *results_out);

uint64_t sh_hash_scenario_results(const ShScenarioResult *results, uint32_t n_jobs);

void sh_run_crn_sentinel_study(const ShRegistry *reg, const ShPairTable *pt,
                               ShPolicyCrnRow *rows_out, int *sig_count_out);

ShQualitySensReport sh_run_quality_sensitivity_study(const ShRegistry *reg, const ShPairTable *pt);

void sh_run_locked_hypotheses(const ShRegistry *reg, const ShPairTable *pt,
                              ShHypothesisResult *c25a, ShHypothesisResult *c25b,
                              ShHypothesisResult *c25c_lic, ShHypothesisResult *c25c_disp,
                              ShHypothesisResult *c25d_neg, ShHypothesisResult *c26_grad);

#endif
