#ifndef DJ_DIAGNOSTICS_H
#define DJ_DIAGNOSTICS_H

#include "analytics.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t policy_rows_written;
    uint32_t quality_rows_written;
    uint32_t disruption_rows_written;
    double max_policy_resilience;
    double min_policy_resilience;
    double quality_spread;
    double disruption_spread;
    bool all_ok;
} DjDiagnosticsSummary;

DjDiagnosticsSummary dj_write_and_verify_diagnostics(const char *out_dir,
                                                     const DjRegistry *reg,
                                                     const DjDeepAnalytics *deep,
                                                     const DjCrnSummary *crn);

bool dj_check_role_action_coverage(const DjRegistry *reg, uint32_t *action_counts_out);
bool dj_check_policy_dominance_sanity(const DjDeepAnalytics *deep);
bool dj_check_crn_invariants(const DjCrnSummary *crn);
bool dj_check_factor_sweep_totals(const DjDeepAnalytics *deep, uint32_t n_rows);
bool dj_check_ledger_conservation_totals(const DjScenarioRow *rows, uint32_t n_rows);

#endif /* DJ_DIAGNOSTICS_H */
