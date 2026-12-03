#ifndef TR_AUDIT_H
#define TR_AUDIT_H

#include "scenarios.h"
#include <stdint.h>

typedef struct {
    uint32_t scenario_count;
    int64_t total_offered;
    int64_t total_issued;
    int64_t total_buffered;
    int64_t total_rejected;
    int64_t total_reversed;
    int64_t total_stored;
    double mean_issued_ratio;
    double mean_uncovered_rev;
    double mean_problem_cred;
    double mean_illegal_log;
} TrPolicyAuditSummary;

typedef struct {
    uint32_t checked_scenarios;
    uint32_t pair_failures;
    uint32_t ledger_failures;
    uint32_t non_finite_total;
    uint32_t oob_total;
    uint32_t missing_total;
    uint32_t self_total;
    uint32_t constant_columns;
    double eco_mean_issued[TR_NUM_ECOSYSTEMS];
    TrPolicyAuditSummary pol_summary[TR_NUM_POLICIES];
    double dis_mean_issued[TR_NUM_DISTURBANCES];
    double dis_mean_reversed_ratio[TR_NUM_DISTURBANCES];
} TrGlobalAudit;

void tr_audit_scenarios(const TrScenarioResult *res, uint32_t count,
                        TrGlobalAudit *out);
bool tr_audit_policy_conservation(const TrGlobalAudit *audit);

#endif
