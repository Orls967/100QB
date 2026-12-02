#ifndef XIETONG_SCENARIOS_H
#define XIETONG_SCENARIOS_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

#define XT_CRN_REPS 48

typedef struct {
    uint32_t scenario_id;
    uint8_t dis_id;
    uint8_t sig_id;
    uint8_t cost_id;
    uint8_t cap_id;
    uint8_t con_id;
    uint8_t pol_id;
} XtScenarioJob;

typedef struct {
    uint8_t policy_id;
    double mean_used;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    bool ge_3se;
    bool is_hampa;
} XtPolicyCrnRow;

typedef struct {
    const char *id;
    double diff;
    double se;
    double t_stat;
    double effect_size;
    bool passed;
    bool is_hampa;
} XtHypothesisResult;

uint32_t xt_build_factorial_jobs(XtScenarioJob *jobs, uint32_t max_jobs);
bool xt_run_factorial_workers(const XtRegistry *reg, const XtPairTable *pt,
                              const XtScenarioJob *jobs, uint32_t n_jobs,
                              int workers, uint32_t rep_id,
                              XtScenarioResult *results_out);
uint64_t xt_hash_scenario_results(const XtScenarioResult *results, uint32_t n_jobs);

void xt_run_crn_sentinel_study(const XtRegistry *reg, const XtPairTable *pt,
                               XtPolicyCrnRow *rows_out, int *sig_count_out);
void xt_run_locked_hypotheses(const XtRegistry *reg, const XtPairTable *pt,
                              XtHypothesisResult *c13a, XtHypothesisResult *c13b_int,
                              XtHypothesisResult *c13b_use, XtHypothesisResult *c13c_eff,
                              XtHypothesisResult *c13c_disp, XtHypothesisResult *c13d_neg);

#endif
