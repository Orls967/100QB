#ifndef HS_STATS_H
#define HS_STATS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

#define HS_NUM_POLICIES 9U
#define HS_CRN_REPS 40U
#define HS_SE_FLOOR 1e-6

typedef struct {
    uint8_t policy_id;
    const char *policy_name;
    double mean_used;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    bool ge_3se;
    bool is_hampa;
} HsCrnRow;

typedef struct {
    const char *id;
    const char *claim;
    double diff;
    double se;
    double t_stat;
    double effect_size;
    bool passed;
    bool is_hampa;
} HsHypothesisResult;

void hs_run_crn_sentinel_study(const HsRegistry *reg, const HsPairTable *pt,
                               HsCrnRow rows[HS_NUM_POLICIES], uint32_t *sig_cnt);
void hs_run_locked_hypotheses(const HsRegistry *reg, const HsPairTable *pt,
                              HsHypothesisResult *h1, HsHypothesisResult *h2,
                              HsHypothesisResult *h3, HsHypothesisResult *placebo);

#endif
