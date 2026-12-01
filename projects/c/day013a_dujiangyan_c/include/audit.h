#ifndef DJ_AUDIT_H
#define DJ_AUDIT_H

#include "model.h"
#include "scenarios.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t checked_rows;
    uint32_t pair_mismatch;
    uint32_t missing_pairs_total;
    uint32_t self_pairs_total;
    uint32_t unbalanced_ledger;
    uint32_t eco_unbalanced;
    uint32_t non_finite;
    uint32_t oob;
    uint32_t constant_columns;
    uint32_t vacuous_flags;
    char constant_col_names[256];
    char vacuous_flag_names[256];
} DjAuditSummary;

typedef struct {
    DjEcoMetricResult eco_metrics[DJ_NUM_ECOSYSTEMS];
    uint32_t distinct_ecosystems;
    double policy_mean_resilience[DJ_NUM_POLICIES];
    double policy_mean_cost_k[DJ_NUM_POLICIES];
    bool policy_pareto[DJ_NUM_POLICIES];
    double dis_mean_resilience[DJ_NUM_DISRUPTIONS];
    double qual_mean_resilience[DJ_NUM_QUALITIES];
} DjAnalyticsSummary;

DjAuditSummary dj_audit_all_scenarios(const DjScenarioRow *rows, uint32_t n_rows);

DjAnalyticsSummary dj_compute_analytics(const DjRegistry *reg,
                                        const DjScenarioRow *rows,
                                        uint32_t n_rows,
                                        const DjEcoAgg *eco_agg);

#endif /* DJ_AUDIT_H */
