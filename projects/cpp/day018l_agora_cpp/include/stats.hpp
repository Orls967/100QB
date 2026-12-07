#pragma once
#include "model.hpp"
#include <cstddef>
#include <string>
#include <vector>

namespace agora {

struct PolicyCrnSummary {
    std::size_t policy_id;
    const char* policy_name;
    std::size_t n;
    double mean_purchasing;
    double mean_departed;
    double mean_allocated_slots;
    double mean_vacant_slots;
    double mean_permit_compliance;
    double mean_vendor_exit;
    double mean_fee_revenue;
    double mean_small_exclusion;
    double mean_slot_utilization;
    double mean_setup_disruption;
    double mean_equity_gap;
    double mean_median_recovery;
    double se_purchasing;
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
    double expected_additive;
    double interaction_ratio;
};

std::size_t CountConstantColumns(const std::vector<ScenarioRow>& rows);
std::vector<PolicyCrnSummary> ComputePolicyCrn(const std::vector<ScenarioRow>& rows);
void EvaluateHypotheses(
    const std::vector<ScenarioRow>& rows,
    std::vector<HypothesisCheck>& out_hyps,
    InteractionCheck& out_inter,
    std::vector<std::string>& out_vac_flags
);

} // namespace agora
