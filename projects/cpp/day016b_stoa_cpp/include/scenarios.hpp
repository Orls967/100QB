#pragma once

#include "model.hpp"
#include "registry.hpp"
#include "types.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace stoa {

struct RunSummary {
    std::vector<ScenarioMetrics> rows;
    uint64_t det_csv_fnv1a = 0;
    uint64_t pair_failures = 0;
    uint64_t ledger_failures = 0;
    int64_t total_observed_pairs = 0;
    int64_t total_missing_pairs = 0;
    int64_t total_self_pairs = 0;
    double elapsed_sec = 0.0;
};

std::vector<ScenarioParams> build_factorial_grid(int32_t limit = NUM_SCENARIOS);

RunSummary run_scenarios_parallel(
    const Registry& reg,
    const PairNetwork& net,
    const std::vector<ScenarioParams>& grid,
    int32_t num_workers);

} // namespace stoa
