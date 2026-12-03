#ifndef BC_STATS_H
#define BC_STATS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

#define BC_NUM_POLICIES 9U
#define BC_CRN_REPS 40U
#define BC_SE_FLOOR 1e-6

typedef struct {
    uint8_t policy_id;
    const char *policy_name;
    double mean_served;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    bool ge_3se;
    bool is_hampa;
} BcCrnRow;

typedef struct {
    const char *id;
    const char *claim;
    double diff;
    double se;
    double t_stat;
    double effect_size;
    bool passed;
    bool is_hampa;
} BcHypothesisResult;

void bc_run_crn_sentinel_study(const BcRegistry *reg, const BcPairTable *pt,
                               BcCrnRow rows[BC_NUM_POLICIES], uint32_t *sig_cnt);
void bc_run_locked_hypotheses(const BcRegistry *reg, const BcPairTable *pt,
                              BcHypothesisResult *h1, BcHypothesisResult *h2,
                              BcHypothesisResult *h3, BcHypothesisResult *placebo);

#endif
