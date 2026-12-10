#pragma once

#include "model.hpp"

#include <string>
#include <vector>

namespace catasto {

constexpr double kZ95 = 1.959963984540054;
constexpr double kZCrit = 3.8905918864131213;
constexpr double kSeFloor = 1e-6;

struct PolicyCRNSummary {
    int policy_id;
    std::string policy_name;
    int n;
    double mean_overlap_area_ratio;
    double mean_boundary_error_ratio;
    double mean_court_case_unit;
    double mean_resolution_time_tick;
    double mean_survey_cost_unit;
    double mean_budget_deficit_unit;
    double mean_smallholder_filing_ratio;
    double mean_owner_loss_unit;
    double diff_court_vs_control;
    double se_court;
    double ci95_low;
    double ci95_high;
    double t_stat;
    double cohens_d;
};

struct HypothesisEval {
    std::string id;
    bool passed;
    bool vacuous;
    double effect_a_pct;
    double effect_b_pct;
    double se;
    double t_stat;
    double cohens_d;
    std::string detail;
};

struct InteractionEval {
    double pol2_effect_court;
    double pol6_effect_court;
    double combined_pol2_pol6_court;
    double interaction_gap_court;
};

struct PlaceboEval {
    bool zero_label_bit_identical;
    double mean_diff_court;
    double se;
    double t_stat;
    bool significant;
};

bool is_vacuous_stat(double t_stat, double cohens_d, double se);

std::vector<PolicyCRNSummary> compute_policy_crn_summary(const std::vector<ScenarioResult>& results);

std::vector<HypothesisEval> evaluate_hypotheses(
    const std::vector<ScenarioResult>& results,
    std::vector<std::string>& vacuous_flags_out);

InteractionEval evaluate_pol2_pol6_interaction(
    const CadastralRegistry& reg,
    const EntitySoA& soa,
    const std::vector<ScenarioResult>& results);

PlaceboEval evaluate_placebo_control(
    const CadastralRegistry& reg,
    const EntitySoA& soa,
    const std::vector<ScenarioResult>& results);

int count_active_policy_levers(const std::vector<PolicyCRNSummary>& pols);

}  // namespace catasto
