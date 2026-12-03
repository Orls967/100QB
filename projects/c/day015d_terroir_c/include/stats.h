#ifndef TR_STATS_H
#define TR_STATS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t policy_id;
    const char *policy_name;
    double mean_issued;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    bool ge_3se;
    bool is_hampa;
} TrCrnRow;

typedef struct {
    const char *id;
    const char *claim;
    double diff;
    double se;
    double t_stat;
    double effect_size;
    bool is_hampa;
    bool passed;
} TrHypothesisResult;

typedef struct {
    double median;
    double mad;
} TrMedianMad;

void tr_run_crn_sentinel_study(const TrRegistry *reg, const TrPairTable *pt,
                               TrCrnRow rows[TR_NUM_POLICIES], uint32_t *sig_cnt);
void tr_run_locked_hypotheses(const TrRegistry *reg, const TrPairTable *pt,
                              TrHypothesisResult *h1, TrHypothesisResult *h2,
                              TrHypothesisResult *h3, TrHypothesisResult *placebo);
uint32_t tr_run_disturbance_policy_matrix(const TrRegistry *reg, const TrPairTable *pt,
                                          double mat[TR_NUM_DISTURBANCES][TR_NUM_POLICIES]);
TrMedianMad tr_compute_median_mad(const double *vals, uint32_t n);
const char *tr_policy_name(uint8_t pol);

#endif
