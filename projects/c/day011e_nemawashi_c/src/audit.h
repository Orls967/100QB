#ifndef DAY011E_AUDIT_H
#define DAY011E_AUDIT_H

#include "pairs.h"

typedef struct {
    int checked_scenarios;
    int non_finite;
    int out_of_bounds;
    int unbalanced;
    int pair_mismatch;
    int constant_columns;
    char constant_col_names[256];
    int all_ok;
} ScenarioAuditSummary;

ScenarioAuditSummary audit_all_scenarios(
    const ScenarioResult *results,
    int n_results,
    const double eco_align[NUM_ECOSYSTEMS],
    const double pol_align[NUM_POLICY],
    int *out_vacuous_count,
    char out_vacuous_msg[256]
);

#endif
