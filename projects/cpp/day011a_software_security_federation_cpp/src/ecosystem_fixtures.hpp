#pragma once
#include "config.hpp"
#include "model.hpp"
#include <array>
#include <string>
#include <vector>

namespace fed {

struct EcosystemFixture {
    int ecosystem_id;
    std::string fixture_id;
    std::string control_name;
    ScenarioParams control_params;
    double sla_max_latency;
    double sla_min_rate;
};

struct EcosystemFixtureResult {
    int ecosystem_id;
    std::string fixture_id;
    std::string ecosystem_code;
    double observed_primary = 0.0;
    double observed_secondary = 0.0;
    bool sla_passed = false;
    int covered_pairs = 0;
};

const std::vector<EcosystemFixture>& canonical_ecosystem_fixtures();

std::vector<EcosystemFixtureResult> run_ecosystem_fixtures(
    const Registry& reg,
    const DepGraph& graph);

std::string format_ecosystem_fixtures_csv(
    const std::vector<EcosystemFixtureResult>& results);

std::array<std::array<double, NUM_ECOSYSTEMS>, NUM_ECOSYSTEMS> compute_handoff_latency_matrix(
    const std::vector<ScenarioResult>& results);

std::string format_handoff_matrix_csv(
    const std::array<std::array<double, NUM_ECOSYSTEMS>, NUM_ECOSYSTEMS>& mat);

} // namespace fed
