#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "scenarios.hpp"

namespace zunft {

struct MetricContrast {
    std::string metric_name;
    double mean_ctrl = 0.0;
    double mean_treat = 0.0;
    double abs_diff = 0.0;
    double rel_pct = 0.0;
    double ci95_low_pct = 0.0;
    double ci95_high_pct = 0.0;
    double welch_t = 0.0;
    double se_diff = 0.0;
    std::size_t n_ctrl = 0;
    std::size_t n_treat = 0;
    bool passed_threshold = false;
};

struct HypothesisReport {
    std::string id;
    std::string scope;
    MetricContrast primary;
    MetricContrast secondary;
    bool corroborated = false;
};

struct InteractionReport {
    double pol0_work = 0.0;
    double pol1_work = 0.0;
    double pol2_work = 0.0;
    double pol8_work = 0.0;
    double expected_additive_work = 0.0;
    double interaction_delta_work = 0.0;
    double pol0_skill = 0.0;
    double pol1_skill = 0.0;
    double pol2_skill = 0.0;
    double pol8_skill = 0.0;
    double expected_additive_skill = 0.0;
    double interaction_delta_skill = 0.0;
};

struct PolicyCrnSummaryEntry {
    int pol_id = 0;
    std::string code;
    std::size_t n = 0;
    double mean_completed_work = 0.0;
    double mean_wasted_material = 0.0;
    double mean_final_skill = 0.0;
    double mean_applied_skill = 0.0;
    double mean_procured_material = 0.0;
    double mean_authenticity_loss = 0.0;
};

struct AllStatsReport {
    HypothesisReport h1;
    HypothesisReport h2;
    HypothesisReport h3;
    InteractionReport interaction;
    std::array<PolicyCrnSummaryEntry, 9> policy_crn;
    double max_conservation_residual = 0.0;
    double mean_observed_pairs = 0.0;
    double mean_missing_pairs = 0.0;
    double mean_self_pairs = 0.0;
    std::size_t constant_metric_columns = 0;
};

AllStatsReport compute_stats_report(const std::vector<ScenarioResult>& results);

} // namespace zunft
