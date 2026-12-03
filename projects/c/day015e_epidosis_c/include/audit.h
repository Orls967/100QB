#ifndef EP_AUDIT_H
#define EP_AUDIT_H

#include "scenarios.h"
#include <stdint.h>

typedef struct {
    uint32_t scenario_count;
    int64_t total_offered;
    int64_t total_transferred_out;
    int64_t total_transferred_in;
    int64_t total_retained;
    int64_t total_rejected;
    int64_t total_lost;
    int64_t total_quarantined;
    double mean_fulfill_ratio;
    double mean_viable_end;
    double mean_dispatched_fail;
    double mean_transit_loss;
} EpPolicyAuditSummary;

typedef struct {
    uint32_t checked_scenarios;
    uint32_t pair_failures;
    uint32_t ledger_failures;
    uint32_t non_finite_total;
    uint32_t oob_total;
    uint32_t missing_total;
    uint32_t self_total;
    uint32_t constant_columns;
    double eco_mean_fulfill[EP_NUM_ECOSYSTEMS];
    EpPolicyAuditSummary pol_summary[EP_NUM_POLICIES];
    double dis_mean_fulfill[EP_NUM_DISTURBANCES];
    double dis_mean_lost_ratio[EP_NUM_DISTURBANCES];
} EpGlobalAudit;

void ep_audit_scenarios(const EpScenarioResult *res, uint32_t count,
                        EpGlobalAudit *out);
bool ep_audit_policy_conservation(const EpGlobalAudit *audit);

#endif
