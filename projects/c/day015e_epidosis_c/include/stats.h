#ifndef EP_STATS_H
#define EP_STATS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint8_t policy_id;
    const char *policy_name;
    double mean_fulfill;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    bool ge_3se;
    bool is_hampa;
} EpCrnRow;

typedef struct {
    const char *id;
    const char *claim;
    double diff;
    double se;
    double t_stat;
    double effect_size;
    bool is_hampa;
    bool passed;
} EpHypothesisResult;

typedef struct {
    double median;
    double mad;
} EpMedianMad;

void ep_run_crn_sentinel_study(const EpRegistry *reg, const EpPairTable *pt,
                               EpCrnRow rows[EP_NUM_POLICIES], uint32_t *sig_cnt);
void ep_run_locked_hypotheses(const EpRegistry *reg, const EpPairTable *pt,
                              EpHypothesisResult *h1, EpHypothesisResult *h2,
                              EpHypothesisResult *h3, EpHypothesisResult *placebo);
uint32_t ep_run_disturbance_policy_matrix(const EpRegistry *reg, const EpPairTable *pt,
                                          double mat[EP_NUM_DISTURBANCES][EP_NUM_POLICIES]);
EpMedianMad ep_compute_median_mad(const double *vals, uint32_t n);
const char *ep_policy_name(uint8_t pol);

#endif
