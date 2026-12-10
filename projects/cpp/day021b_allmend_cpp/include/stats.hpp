#pragma once
#include "audit.hpp"
#include "model.hpp"
#include <string>
#include <vector>

namespace allmend {

struct PolicyCRNSummary {
    int policy_id;
    std::string policy_name;
    int n;
    double mean_grazed;
    double mean_trampled;
    double mean_trespass;
    double mean_grazing_wait;
    double mean_small_wait;
    double mean_trespass_wait;
    double mean_no_show;
    double mean_winter_idle;
    double diff_trample_vs_ctrl;
    double se_trample;
    double ci95_low;
    double ci95_high;
    double t_stat;
    double cohens_d;
};

struct HypothesisResult {
    std::string id;
    bool passed;
    bool vacuous;
    double effect_pct_a;
    double effect_pct_b;
    double se;
    double t_stat;
    std::string detail;
};

struct CriterionResult {
    std::string id;
    std::string description;
    std::string status;
    std::string measured;
    std::string threshold;
};

std::vector<PolicyCRNSummary> compute_policy_crn(
    const std::vector<ScenarioResult>& results,
    std::vector<std::string>& vac_flags
);

std::vector<HypothesisResult> evaluate_hypotheses(
    const std::vector<ScenarioResult>& results,
    std::vector<std::string>& vac_flags
);

std::vector<CriterionResult> evaluate_criteria(
    int unused_roles, int min_role_use, int eco_distinct,
    const AllPairsAuditSummary& audit_sum,
    bool trace_valid, bool run_parity, bool workers_parity,
    int row_count, int svg_count, int svg_types, int max_svg_bytes, int manifest_entries,
    const std::vector<HypothesisResult>& hyps,
    const std::vector<std::string>& vac_flags,
    bool archive_verified, const std::string& spec_hash,
    bool portability_ok, int logic_non_catalog,
    bool fixtures_ok
);

} // namespace allmend
