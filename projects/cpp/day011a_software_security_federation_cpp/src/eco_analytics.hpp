#pragma once
#include "config.hpp"
#include "model.hpp"
#include "registry.hpp"
#include <array>
#include <string>
#include <vector>

namespace fed {

struct EcoBenchmarkReport {
    int ecosystem_id = 0;
    std::string code;
    std::string name;
    std::string primary_metric;
    double mean_primary = 0.0;
    double median_primary = 0.0;
    double mad_primary = 0.0;
    double p95_primary = 0.0;
    double best_policy_val = 0.0;
    double worst_policy_val = 0.0;
    int best_policy_id = 0;
    int worst_policy_id = 0;
    double spread_ratio = 0.0;
    bool non_constant = false;
};

struct FederationTradeoffRow {
    int policy_id = 0;
    std::string policy_code;
    std::array<double, NUM_ECOSYSTEMS> eco_scores{};
    double composite_score = 0.0;
};

std::vector<EcoBenchmarkReport> compute_ecosystem_benchmarks(
    const std::vector<ScenarioResult>& results);

std::vector<FederationTradeoffRow> compute_policy_ecosystem_tradeoffs(
    const std::vector<ScenarioResult>& results);

std::string format_ecosystem_report_csv(
    const std::vector<EcoBenchmarkReport>& reports);

std::string format_tradeoff_matrix_csv(
    const std::vector<FederationTradeoffRow>& rows);

double evaluate_source_forge_readiness(const ScenarioResult& r);
double evaluate_registry_index_freshness(const ScenarioResult& r);
double evaluate_build_foundry_integrity(const ScenarioResult& r);
double evaluate_dep_graph_resilience(const ScenarioResult& r);
double evaluate_image_harbor_hygiene(const ScenarioResult& r);
double evaluate_disclosure_sentinel_accuracy(const ScenarioResult& r);
double evaluate_production_frontline_sla(const ScenarioResult& r);

} // namespace fed
