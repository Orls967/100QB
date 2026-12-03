#ifndef KL_AUDIT_H
#define KL_AUDIT_H

#include "model.h"

typedef struct {
    int total_checked;
    int pair_failures;
    int ledger_failures;
    int non_finite_count;
    int oob_count;
    int constant_columns;
    int vacuous_count;
    char vacuous_notes[512];
} kl_audit_summary_t;

typedef struct {
    int pol_idx;
    int count;
    int unbalanced;
    double mean_fulfill_pct;
    double mean_expired_per_1000;
    double mean_wait_hr;
    double mean_dist_su;
} kl_policy_audit_row_t;

void kl_audit_scenarios(const kl_scenario_res_t *results, int n_jobs,
                        kl_audit_summary_t *out);
void kl_audit_policy_conservation(const kl_scenario_res_t *results, int n_jobs,
                                  kl_policy_audit_row_t *rows);

#endif
