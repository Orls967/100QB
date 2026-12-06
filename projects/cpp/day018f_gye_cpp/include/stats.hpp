#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>
#include "scenarios.hpp"

namespace gye {

struct PolicyCrnRow {
    std::size_t pol = 0;
    std::size_t n = 0;
    double claims_paid_fund_unit = 0.0;
    double final_reserve_fund_unit = 0.0;
    double reserve_depletion_unit = 0.0;
    double reinsurance_premium_paid_fund_unit = 0.0;
    double denied_claim_unit = 0.0;
    double member_exit_unit = 0.0;
    double basis_risk_gap_unit = 0.0;
    double median_payout_delay_tick = 0.0;
    double solvency_ratio = 0.0;
    double loss_correlation_index = 0.0;
    double insured_value_retention_ratio = 0.0;
    double median_recovery_tick = 0.0;
};

struct MetricContrast {
    std::string metric_name;
    std::size_t n_ctrl = 0;
    std::size_t n_treat = 0;
    double mean_ctrl = 0.0;
    double mean_treat = 0.0;
    double abs_diff = 0.0;
    double rel_pct = 0.0;
    double ci95_low_pct = 0.0;
    double ci95_high_pct = 0.0;
    double welch_t = 0.0;
    double se_diff = 0.0;
    double cohen_d = 0.0;
    bool hampa_flag = false;
    bool passed_threshold = false;
};

struct HypothesisReport {
    std::string id;
    std::string scope;
    bool corroborated = false;
    MetricContrast primary;
    MetricContrast secondary;
};

struct InteractionReport {
    std::string id;
    double pol0_reserve_depl = 0.0;
    double pol2_reserve_depl = 0.0;
    double pol6_reserve_depl = 0.0;
    double pol8_reserve_depl = 0.0;
    double substitution_index = 0.0;
    bool non_additive_detected = false;
};

struct AllStatsReport {
    std::array<PolicyCrnRow, NUM_POLICIES> policy_crn{};
    std::array<HypothesisReport, 3> hypotheses{};
    InteractionReport interaction;
    double max_conservation_residual = 0.0;
    std::size_t constant_columns = 0;
    std::vector<std::string> vacuous_flags;
    bool all_metrics_finite = true;
    double mean_observed_pairs = 0.0;
    double mean_missing_pairs = 0.0;
    double mean_self_pairs = 0.0;
};

AllStatsReport compute_stats_report(const std::vector<ScenarioResult>& results);

} // namespace gye
