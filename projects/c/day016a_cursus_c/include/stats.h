#ifndef CURSUS_STATS_H
#define CURSUS_STATS_H

#include "model.h"
#include <stdint.h>

#define CR_CRN_REPS 40
#define CR_SE_FLOOR 1e-6

typedef struct {
    int32_t pol_id;
    double mean_ontime_pct;
    double ci95;
    double diff_vs_ctrl;
    double se;
    double t_stat;
    double effect_size;
    int ge_3se;
    int is_hampa;
} cr_policy_crn_t;

typedef struct {
    int pass;
    double diff;
    double se;
    double t_stat;
    double effect_size;
    int is_hampa;
} cr_hyp_res_t;

typedef struct {
    double add_expected_ontime;
    double pol8_observed_ontime;
    double delta_ontime;
    double t_ontime;
    double add_expected_missed;
    double pol8_observed_missed;
    double delta_missed;
    double t_missed;
} cr_interaction_t;

typedef struct {
    double param;
    double primary_val;
    double secondary_val;
} cr_tradeoff_pt_t;

typedef struct {
    cr_policy_crn_t pol_summary[CR_NUM_POLICIES];
    cr_hyp_res_t h1_pol1_missed;
    cr_hyp_res_t h2_pol5_disrupted;
    cr_hyp_res_t h3_pol2_deadline_miss;
    cr_hyp_res_t placebo;
    cr_interaction_t pol8_inter;
    double dis_ontime[CR_NUM_DIS];
    double dis_missed[CR_NUM_DIS];
    double dis_wait[CR_NUM_DIS];
    double sch_ontime[CR_NUM_SCH];
    double cap_ontime[CR_NUM_CAP];
    double rule_ontime[CR_NUM_RULES];
    double pol_throughput[CR_NUM_POLICIES];
    double pol_disparity[CR_NUM_POLICIES];
    cr_tradeoff_pt_t tradeoff_pol1[4];
    cr_tradeoff_pt_t tradeoff_pol2[4];
    cr_tradeoff_pt_t tradeoff_pol3[4];
    int32_t constant_columns;
    int32_t non_finite_count;
    int32_t oob_count;
    int32_t vacuous_count;
} cr_stats_report_t;

void cr_compute_stats(const cr_scenario_out_t *results, int32_t n_scenarios, cr_stats_report_t *out);

#endif
