#ifndef SHAKKEI_AUDIT_H
#define SHAKKEI_AUDIT_H

#include "pairs.h"

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t total_scenarios;
    uint32_t pair_mismatch_count;
    uint64_t total_missing_pairs;
    uint64_t total_self_pairs;
    uint32_t ledger_unbalanced_count;
    uint32_t non_finite_count;
    uint32_t out_of_bounds_count;
    uint32_t constant_columns_count;
    uint32_t vacuous_flags_count;
    double mean_licensed_ratio;
    double mean_sublicense_ratio;
    double mean_rejection_ratio;
    double mean_loss_ratio;
    double mean_queued_ratio;
    double mean_health_score;
} ShAuditSummary;

ShAuditSummary sh_audit_all_scenarios(const ShScenarioResult *results, uint32_t n_jobs);
bool sh_write_audits_json(const char *out_dir, const ShAuditSummary *sum);

#endif
