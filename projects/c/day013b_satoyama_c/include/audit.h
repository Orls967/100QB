#ifndef SY_AUDIT_H
#define SY_AUDIT_H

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
} SyAuditSummary;

typedef struct {
    SyEcoMetricResult eco_metrics[SY_NUM_ECOSYSTEMS];
    uint32_t distinct_ecosystems;
    double policy_mean_resilience[SY_NUM_POLICIES];
    double policy_mean_cost_k[SY_NUM_POLICIES];
    bool policy_pareto[SY_NUM_POLICIES];
    double dis_mean_resilience[SY_NUM_DISRUPTIONS];
    double qual_mean_resilience[SY_NUM_QUALITIES];
} SyAnalyticsSummary;

SyAuditSummary sy_audit_all_scenarios(const SyScenarioRow *rows, uint32_t n_rows);

SyAnalyticsSummary sy_compute_analytics(const SyRegistry *reg,
                                        const SyScenarioRow *rows,
                                        uint32_t n_rows,
                                        const SyEcoAgg *eco_agg);

#endif /* SY_AUDIT_H */
