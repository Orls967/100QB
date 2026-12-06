#pragma once

#include "model.hpp"

#include <string>
#include <vector>

namespace taxis {

constexpr double kSEFloor = 1e-6;

struct PolicySummary {
    int policy_id = 0;
    std::string policy_code;
    int n_rep = 0;
    double mean_carried_load = 0.0;
    double mean_abandoned_load = 0.0;
    double mean_stranded_load = 0.0;
    double mean_prop_delay = 0.0;
    double mean_on_time_ratio = 0.0;
    double mean_conn_ratio = 0.0;
    double mean_overtime = 0.0;
    double mean_policy_cost = 0.0;
    double delta_delay_vs_ctrl = 0.0;
    double se_delay_diff = kSEFloor;
    double t_stat_delay = 0.0;
    double cohen_d_delay = 0.0;
    bool vacuous = false;
};

struct HypothesisResult {
    std::string id;
    bool passed = false;
    double metric_a_pct = 0.0;
    double metric_b_pct = 0.0;
    double t_stat_a = 0.0;
    double t_stat_b = 0.0;
    std::string detail;
};

struct CRNReport {
    std::vector<PolicySummary> policies;
    std::vector<HypothesisResult> hypotheses;
    double pol1_x_pol5_interaction = 0.0;
    double pol1_x_pol5_interaction_se = kSEFloor;
    double placebo_t_stat = 0.0;
    bool placebo_significant = false;
    std::vector<std::string> vacuous_flags;
};

CRNReport analyze_crn(const std::vector<ScenarioResult>& results);

} // namespace taxis
