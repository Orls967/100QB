#ifndef LM_AUDIT_H
#define LM_AUDIT_H

#include "scenarios.h"
#include <stdint.h>

typedef struct {
    uint32_t checked_scenarios;
    uint32_t pair_failures;
    uint32_t missing_total;
    uint32_t self_total;
    uint32_t ledger_failures;
    uint32_t non_finite_total;
    uint32_t oob_total;
    uint32_t constant_columns;
    double eco_mean_deployed[LM_NUM_ECOSYSTEMS];
} LmAuditSummary;

LmAuditSummary lm_audit_all_scenarios(const LmScenarioResult *res, uint32_t count);

#endif
