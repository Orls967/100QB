#ifndef GONGSHENG_SCENARIOS_H
#define GONGSHENG_SCENARIOS_H

#include "pairs.h"
#include "registry.h"

#include <stdbool.h>
#include <stdint.h>

#define GS_CRN_REPS 48

typedef struct {
    uint32_t scenario_id;
    uint8_t dis_id;
    uint8_t hab_id;
    uint8_t cost_id;
    uint8_t cap_id;
    uint8_t con_id;
    uint8_t pol_id;
} GsScenarioJob;

typedef struct {
    uint8_t policy_id;
    double mean_occupied;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    bool ge_3se;
    bool is_hampa;
} GsPolicyCrnRow;

typedef struct {
    const char *id;
    double diff;
    double se;
    double t_stat;
    double effect_size;
    bool passed;
    bool is_hampa;
} GsHypothesisResult;

uint32_t gs_build_factorial_jobs(GsScenarioJob *jobs, uint32_t max_jobs);
bool gs_run_factorial_workers(const GsRegistry *reg, const GsPairTable *pt,
                              const GsScenarioJob *jobs, uint32_t n_jobs,
                              int workers, uint32_t rep_id,
                              GsScenarioResult *results_out);
uint64_t gs_hash_scenario_results(const GsScenarioResult *results, uint32_t n_jobs);

void gs_run_crn_sentinel_study(const GsRegistry *reg, const GsPairTable *pt,
                               GsPolicyCrnRow *rows_out, int *sig_count_out);
void gs_run_locked_hypotheses(const GsRegistry *reg, const GsPairTable *pt,
                              GsHypothesisResult *c13a, GsHypothesisResult *c13b,
                              GsHypothesisResult *c13c, GsHypothesisResult *c13d_placebo);

#endif
