#ifndef CLOACA_STATS_H
#define CLOACA_STATS_H

#include "model.h"
#include "registry.h"
#include "scenarios.h"

typedef struct {
    char policy_id[16];
    char policy_name[36];
    int count;
    double mean_treated;
    double mean_overflow;
    double mean_dispensed;
    double mean_contaminated;
    double mean_septic_peak;
    double mean_desludge_wait;
    double mean_alley_wait;
    double mean_flood_wait;
    double mean_no_show_idle;
    double mean_dryseason_idle;
    double se_treated;
    double ci95_low_treated;
    double ci95_high_treated;
    double diff_vs_control_treated_pct;
    int active_lever;
} cl_policy_crn_entry_t;

typedef struct {
    char id[40];
    int passed;
    int vacuous;
    double primary_change_pct;
    double tradeoff_change_pct;
    double t_stat;
    double cohens_d;
    char note[64];
} cl_hypothesis_eval_t;

typedef struct {
    double pol1_effect_treated;
    double pol2_effect_treated;
    double combined_pol1_pol2_treated;
    double interaction_gap;
} cl_interaction_eval_t;

typedef struct {
    int zero_label_bit_identical;
    double mean_diff_treated;
    double se;
    double t_stat;
    int significant;
} cl_placebo_eval_t;

typedef struct {
    char id[36];
    char description[96];
    char status[20];
    char measured[96];
    char threshold[64];
} cl_criterion_result_t;

typedef struct {
    int reg_audit_ok;
    int unused_roles;
    int min_role_usage;
    int pair_fail;
    int self_pairs;
    int hole_neg_ctrl_ok;
    int sensitivity_pair_ok;
    int trace_valid;
    int ledger_fail;
    int non_finite;
    int oob;
    int fixtures_ok;
    int eco_distinct;
    char run1_hash[32];
    char run2_hash[32];
    int worker_parity_ok;
    int scenario_rows;
    int svg_count;
    int svg_chart_types;
    int max_svg_bytes;
    int manifest_entries;
    int constant_columns;
    int vacuous_count;
    cl_policy_crn_entry_t policy_crn[CL_NUM_POLICIES];
    cl_hypothesis_eval_t hypotheses[3];
    cl_placebo_eval_t placebo;
    int archive_verified;
    int spec_hash_locked;
    int portability_ok;
    int logic_lines_non_cat;
    int tracked_files_project;
} cl_criterion_input_t;

void cl_evaluate_policy_crn(const cl_scenario_result_t *results, int count, cl_policy_crn_entry_t out[CL_NUM_POLICIES]);
void cl_evaluate_hypotheses(
    const cl_scenario_result_t *results,
    int count,
    cl_hypothesis_eval_t out[3],
    char vac_flags[8][96],
    int *vac_count
);
cl_interaction_eval_t cl_evaluate_interaction(const cl_registry_t *reg, const cl_scenario_spec_t *sentinel, int sent_count);
cl_placebo_eval_t cl_evaluate_placebo(const cl_registry_t *reg, const cl_scenario_spec_t *sentinel, int sent_count);
void cl_evaluate_criteria(const cl_criterion_input_t *in, cl_criterion_result_t out[15]);

#endif
