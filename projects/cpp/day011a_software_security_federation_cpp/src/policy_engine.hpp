#pragma once
#include "config.hpp"
#include "model.hpp"
#include <array>
#include <string>
#include <vector>

namespace fed {

struct PolicyDecisionWeights {
    int policy_id;
    std::string code;
    int64_t triage_priority_fp;
    int64_t auto_yank_threshold_fp;
    int64_t provenance_strictness_fp;
    int64_t lockfile_clamp_depth;
    int64_t canary_gate_ratio_fp;
    int64_t rollback_sensitivity_fp;
    int64_t cross_eco_sync_bonus_fp;
};

struct PolicyAuditRow {
    int policy_id = 0;
    std::string code;
    int count = 0;
    double mean_exposure = 0.0;
    double mean_downtime = 0.0;
    double mean_availability = 0.0;
    double mean_cost = 0.0;
    double mean_fp_rate = 0.0;
    double mean_blocked = 0.0;
    double efficiency_ratio = 0.0;
};

const std::array<PolicyDecisionWeights, NUM_POLICIES>& policy_decision_weights();

std::vector<PolicyAuditRow> summarize_policies(
    const std::vector<ScenarioResult>& results);

std::string format_policy_audit_csv(
    const std::vector<PolicyAuditRow>& rows);

bool is_policy_pareto_dominated(
    const PolicyAuditRow& candidate,
    const std::vector<PolicyAuditRow>& all_rows);

} // namespace fed
