#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "scenarios.hpp"

namespace transhumance {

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
    double cohen_d = 0.0;
    std::size_t n_ctrl = 0;
    std::size_t n_treat = 0;
    bool passed_threshold = false;
    bool vacuous = false;
};

struct PolicyCrnEntry {
    int pol_id = 0;
    std::string code;
    std::size_t n = 0;
    double mean_collision_death = 0.0;
    double mean_safe_crossing = 0.0;
    double mean_turned_back = 0.0;
    double mean_traffic_delay = 0.0;
    double mean_traffic_diversion = 0.0;
    double mean_habitat_connectivity = 0.0;
};

struct HypothesisReport {
    std::string id;
    std::string scope;
    MetricContrast primary;
    MetricContrast secondary;
    bool corroborated = false;
    bool vacuous = false;
};

struct InteractionReport {
    double pol0_collision = 0.0;
    double pol1_collision = 0.0;
    double pol2_collision = 0.0;
    double pol8_collision = 0.0;
    double expected_additive_collision = 0.0;
    double interaction_delta_collision = 0.0;
    double pol0_safe = 0.0;
    double pol1_safe = 0.0;
    double pol2_safe = 0.0;
    double pol8_safe = 0.0;
    double expected_additive_safe = 0.0;
    double interaction_delta_safe = 0.0;
};

struct AllStatsReport {
    HypothesisReport h1;
    HypothesisReport h2;
    HypothesisReport h3;
    InteractionReport interaction;
    std::array<PolicyCrnEntry, 9> policy_crn;
    std::vector<std::string> vacuous_flags;
    std::size_t constant_metric_columns = 0;
    std::size_t non_finite_count = 0;
    std::size_t active_policy_levers = 0;
    double max_conservation_residual = 0.0;
    double mean_observed_pairs = 0.0;
    double mean_missing_pairs = 0.0;
    double mean_self_pairs = 0.0;
    double mean_habitat_connectivity = 0.0;
};

struct BenchSummary {
    double median_ms = 0.0;
    double mad_ms = 0.0;
    double min_ms = 0.0;
    double max_ms = 0.0;
};

AllStatsReport compute_stats_report(const std::vector<ScenarioResult>& results);
BenchSummary compute_bench_summary(const std::vector<double>& samples_ms);

} // namespace transhumance
