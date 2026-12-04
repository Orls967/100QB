#ifndef CURSUS_AUDIT_H
#define CURSUS_AUDIT_H

#include "model.h"
#include "stats.h"
#include <stdint.h>

typedef struct {
    uint64_t expected_pairs;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    int64_t pair_failures;
    int64_t ledger_failures;
    int hole_neg_ctrl_ok;
    int sensitivity_pair_ok;
    int trace_valid;
    int constant_columns;
    int loop_allocs;
} cr_audit_summary_t;

void cr_run_audit(const cr_registry_t *reg,
                  const cr_graph_t *graph,
                  const cr_scenario_out_t *results,
                  int32_t n_scenarios,
                  const cr_stats_report_t *stats,
                  cr_audit_summary_t *out);

int cr_write_trace_csv(const char *out_dir,
                       const cr_registry_t *reg,
                       const cr_graph_t *graph,
                       const cr_scenario_out_t *results,
                       int32_t n_scenarios);

#endif
