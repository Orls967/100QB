#pragma once

#include "model.hpp"
#include "registry.hpp"
#include "scenarios.hpp"
#include <array>
#include <string>
#include <vector>

namespace annona::stats {

struct PolicyCRNEntry {
    std::string policy_id;
    std::string policy_name;
    int count{0};
    double mean_fulfilled{0.0};
    double mean_lapsed{0.0};
    double mean_distributed_stock{0.0};
    double mean_spoiled_stock{0.0};
    double mean_price_peak{0.0};
    double mean_order_wait{0.0};
    double mean_smallholder_wait{0.0};
    double mean_export_wait{0.0};
    double mean_no_show_idle{0.0};
    double mean_offseason_idle{0.0};
    double se_fulfilled{0.0};
    double ci95_low_fulfilled{0.0};
    double ci95_high_fulfilled{0.0};
    double diff_vs_control_fulfilled_pct{0.0};
    bool active_lever{false};
};

struct HypothesisEval {
    std::string id;
    bool passed{false};
    bool vacuous{false};
    double primary_change_pct{0.0};
    double tradeoff_change_pct{0.0};
    double t_stat{0.0};
    double cohens_d{0.0};
    std::string note;
};

struct InteractionEval {
    double pol1_effect_fulfilled{0.0};
    double pol2_effect_fulfilled{0.0};
    double combined_pol1_pol2_fulfilled{0.0};
    double interaction_gap{0.0};
};

struct PlaceboEval {
    bool zero_label_bit_identical{false};
    double mean_diff_fulfilled{0.0};
    double se{0.0};
    double t_stat{0.0};
    bool significant{false};
};

struct CriterionResult {
    std::string id;
    std::string description;
    std::string status;
    std::string measured;
    std::string threshold;
};

struct CriterionInput {
    bool reg_audit_ok{false};
    int unused_roles{0};
    int min_role_usage{0};
    int pair_fail{0};
    int self_pairs{0};
    bool hole_neg_ctrl_ok{false};
    bool sensitivity_pair_ok{false};
    bool trace_valid{false};
    int ledger_fail{0};
    int non_finite{0};
    int oob{0};
    bool fixtures_ok{false};
    int eco_distinct{0};
    std::string run1_hash;
    std::string run2_hash;
    bool worker_parity_ok{false};
    int scenario_rows{0};
    int svg_count{0};
    int svg_chart_types{0};
    int max_svg_bytes{0};
    int manifest_entries{0};
    int constant_columns{0};
    std::vector<std::string> vacuous_flags;
    std::array<PolicyCRNEntry, scenarios::kNumPolicies> policy_crn;
    std::vector<HypothesisEval> hypotheses;
    PlaceboEval placebo;
    bool archive_verified{false};
    bool spec_hash_locked{false};
    bool portability_ok{false};
    int logic_lines_non_cat{0};
    int tracked_files_project{0};
};

std::array<PolicyCRNEntry, scenarios::kNumPolicies> evaluate_policy_crn(const std::vector<model::ScenarioResult>& results);
std::vector<HypothesisEval> evaluate_hypotheses(const std::vector<model::ScenarioResult>& results, std::vector<std::string>& vac_flags);
InteractionEval evaluate_interaction(const registry::Registry& reg, const std::vector<scenarios::ScenarioSpec>& sentinel);
PlaceboEval evaluate_placebo(const registry::Registry& reg, const std::vector<scenarios::ScenarioSpec>& sentinel);
std::vector<CriterionResult> evaluate_criteria(const CriterionInput& in);

} // namespace annona::stats
