#ifndef KL_STATS_H
#define KL_STATS_H

#include "model.h"
#include "registry.h"

#define KL_CRN_REPS 40

typedef struct {
    int pol_idx;
    const char *policy_name;
    double mean_fulfill_pct;
    double ci95_fulfill_pct;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    int ge_3se;
    int is_hampa;
} kl_policy_crn_t;

typedef struct {
    const char *id;
    const char *metric;
    double mean_diff;
    double se;
    double t_stat;
    double effect_size;
    int passed;
    int is_hampa;
} kl_hypothesis_res_t;

typedef struct {
    double add_expected_fulfill;
    double pol8_observed_fulfill;
    double interaction_delta_fulfill;
    double interaction_se_fulfill;
    double interaction_t_fulfill;
    double add_expected_low_match;
    double pol8_observed_low_match;
    double interaction_delta_low_match;
    double interaction_se_low_match;
    double interaction_t_low_match;
} kl_interaction_res_t;

typedef struct {
    double param_val;
    double primary_metric;
    double secondary_metric;
} kl_tradeoff_pt_t;

typedef struct {
    const char *policy_name;
    const char *param_name;
    const char *primary_name;
    const char *secondary_name;
    kl_tradeoff_pt_t pts[4];
} kl_tradeoff_curve_t;

typedef struct {
    int dis_idx;
    const char *name;
    double mean_fulfill_pct;
    double mean_expired_per_1000;
    double mean_wait_hr;
} kl_disturbance_summary_t;

typedef struct {
    kl_policy_crn_t policies[KL_NUM_POL];
    kl_hypothesis_res_t h1_pol2_expired;
    kl_hypothesis_res_t h2_pol4_far_fulfill;
    kl_hypothesis_res_t h3_pol1_low_match;
    kl_hypothesis_res_t h4_placebo_ctrl;
    kl_interaction_res_t pol8_interaction;
    kl_tradeoff_curve_t tradeoffs[3];
    int sig_policies;
} kl_crn_study_t;

void kl_paired_stats(const double *a, const double *b, int n, double *out_mean_diff,
                     double *out_se, double *out_t, double *out_d, int *out_hampa);
void kl_run_crn_study(const kl_registry_t *reg, kl_crn_study_t *out);
void kl_compute_disturbance_summary(const kl_scenario_res_t *results, int n_jobs,
                                    kl_disturbance_summary_t *out_arr);
void kl_compute_median_mad(const double *vals, int n, double *out_med, double *out_mad);

#endif
