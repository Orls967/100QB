#ifndef LM_STATS_H
#define LM_STATS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

#define LM_NUM_POLICIES 9U
#define LM_CRN_REPS 40U
#define LM_SE_FLOOR 1e-6

typedef struct {
    uint8_t policy_id;
    const char *policy_name;
    double mean_deployed;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    bool ge_3se;
    bool is_hampa;
} LmCrnRow;

typedef struct {
    const char *id;
    const char *claim;
    double diff;
    double se;
    double t_stat;
    double effect_size;
    bool passed;
    bool is_hampa;
} LmHypothesisResult;

void lm_run_crn_sentinel_study(const LmRegistry *reg, const LmPairTable *pt,
                               LmCrnRow rows[LM_NUM_POLICIES], uint32_t *sig_cnt);
void lm_run_locked_hypotheses(const LmRegistry *reg, const LmPairTable *pt,
                              LmHypothesisResult *h1, LmHypothesisResult *h2,
                              LmHypothesisResult *h3, LmHypothesisResult *placebo);

#endif
