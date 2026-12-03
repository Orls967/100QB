#ifndef BC_AUDIT_H
#define BC_AUDIT_H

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
    double eco_mean_served[BC_NUM_ECOSYSTEMS];
} BcAuditSummary;

BcAuditSummary bc_audit_all_scenarios(const BcScenarioResult *res, uint32_t count);

#endif
