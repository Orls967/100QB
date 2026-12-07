#pragma once

#include "model.hpp"

#include <string>
#include <vector>

namespace clepsydra {

struct PolicyCrnSummary {
    std::size_t policy_id;
    const char* policy_name;
    std::size_t n;
    double mean_delivered_water;
    double mean_unmet_demand;
    double mean_desalinated_water;
    double mean_recycled_water;
    double mean_consumed_energy;
    double mean_energy_cost;
    double mean_brine_discharge;
    double mean_treatment_energy;
    double mean_peak_demand;
    double mean_equity_gap;
    double mean_storage_util;
    double mean_median_recovery;
    double se_unmet;
    double ci95_low;
    double ci95_high;
    double t_stat_vs_control;
    double cohens_d_vs_control;
    bool vacuous;
};

struct HypothesisCheck {
    const char* id;
    const char* description;
    bool passed;
    double metric_a_pct_change;
    double metric_b_pct_change;
    double t_a;
    double t_b;
    double d_a;
    double d_b;
    bool vacuous;
};

struct InteractionCheck {
    const char* name;
    double pol1_effect;
    double pol2_effect;
    double pol8_effect;
    double expected_additive;
    double interaction_gap;
};

std::size_t count_constant_columns(const std::vector<ScenarioRow>& rows);
std::vector<PolicyCrnSummary> compute_policy_crn(const std::vector<ScenarioRow>& rows);
void evaluate_hypotheses(
    const std::vector<ScenarioRow>& rows,
    std::vector<HypothesisCheck>& out_hyps,
    InteractionCheck& out_inter,
    std::vector<std::string>& out_vacuous);

} // namespace clepsydra
