#pragma once

#include "model.hpp"
#include "registry.hpp"

#include <array>
#include <string>
#include <vector>

namespace taxis {

struct AuditSummary {
    int non_finite_count = 0;
    int oob_count = 0;
    int ledger_failures = 0;
    int pair_failures = 0;
    int64_t max_self_pairs = 0;
    int constant_columns = 0;
    int eco_distinct_count = 0;
    bool hole_ctrl_ok = false;
    bool sensitivity_ok = false;
    bool hand_fixtures_ok = false;
    bool placebo_bit_exact = false;
    int live_levers = 0;
};

bool run_hand_fixtures();
AuditSummary check_results(const Registry& reg, const std::vector<ScenarioResult>& results, const std::array<EcoBenchmarkResult, kNumEcosystems>& eco_bench);
bool verify_grid_coverage(const std::vector<ScenarioResult>& results);
std::array<double, kNumEcosystems> compute_ecosystem_composite_scores(
    const Registry& reg,
    double on_time,
    double conn_ratio,
    double slot_util,
    double ts_util
);
int count_distinct_ecosystem_scores(const std::array<double, kNumEcosystems>& scores);
bool verify_ledger_conservation_invariants(const std::vector<ScenarioResult>& results);

} // namespace taxis
