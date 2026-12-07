#pragma once

#include "audit.hpp"
#include "model.hpp"
#include <string>
#include <vector>

namespace komorebi {

struct PolicyCrnSummary {
    uint8_t policy = 0;
    size_t count = 0;
    double charged_mean = 0.0;
    double balked_mean = 0.0;
    double delivered_mean = 0.0;
    double curtailed_mean = 0.0;
    double peak_load_mean = 0.0;
    double queue_wait_mean = 0.0;
    double flexible_wait_mean = 0.0;
    double highway_wait_mean = 0.0;
    double fleet_wait_mean = 0.0;
    double no_show_idle_mean = 0.0;
    double offpeak_idle_mean = 0.0;
    double queue_wait_se = 0.0;
};

struct HypothesisReport {
    const char* id = "";
    bool supported = false;
    bool vacuous = false;
    double t_a = 0.0;
    double t_b = 0.0;
    double d_a = 0.0;
    double d_b = 0.0;
    double effect_a_pct = 0.0;
    double effect_b_pct = 0.0;
    double se_min = 0.0;
};

struct CriterionEval {
    const char* id = "";
    const char* status = "";
    double value = 0.0;
    double threshold = 0.0;
    std::string note;
};

struct DisruptionSummary {
    const char* disruption = "";
    size_t count = 0;
    double peak_load_mean = 0.0;
    double queue_wait_mean = 0.0;
    double curtailed_mean = 0.0;
};

std::vector<PolicyCrnSummary> SummarizePolicies(const std::vector<ScenarioResult>& results);
std::vector<DisruptionSummary> SummarizeDisruptions(const std::vector<ScenarioResult>& results);
double ComputePolicySpread(const std::vector<PolicyCrnSummary>& pols);
std::vector<double> ComputeCapacitySensitivity(const std::vector<ScenarioResult>& results);
std::vector<double> ComputeRuleSensitivity(const std::vector<ScenarioResult>& results);
void EvaluateHypotheses(
    const std::vector<ScenarioResult>& results,
    std::vector<HypothesisReport>& reports_out,
    std::vector<std::string>& vacuous_flags_out,
    double& interaction_pol1_pol2_out);

std::vector<CriterionEval> EvaluateCriteria(
    size_t scenarios_run,
    uint16_t min_role_cov,
    bool observed_pairs_ok,
    uint64_t missing_pairs_total,
    uint64_t self_pairs_total,
    const AuditSummary& audit,
    bool eco_diff_ok,
    const std::string& run1_hash,
    const std::string& run2_hash,
    const std::string& small_hash,
    bool worker_parity_ok,
    size_t svg_count,
    size_t svg_chart_types,
    size_t svg_max_bytes,
    size_t svg_unique_hashes,
    size_t manifest_entries,
    const std::vector<std::string>& vacuous_flags,
    const std::vector<PolicyCrnSummary>& policy_summary,
    const std::vector<HypothesisReport>& hypotheses,
    bool archive_verified,
    const std::string& spec_lock_hash,
    size_t logic_lines_non_catalog);

}  // namespace komorebi
