#pragma once

#include "model.hpp"
#include "pairs.hpp"
#include "registry.hpp"

#include <cstdint>
#include <vector>

namespace catasto {

struct RunSummaryMetrics {
    double sim_seconds = 0.0;
    uint64_t csv_fnv1a = 0;
    int scenario_count = 0;
    uint64_t pair_failures = 0;
    uint64_t ledger_failures = 0;
    uint64_t non_finite_count = 0;
    uint64_t out_of_bounds_count = 0;
    uint64_t total_self_pairs = 0;
    uint64_t total_missing_pairs = 0;
    std::vector<ScenarioResult> results;
};

std::vector<int> build_small_scenario_ids();

RunSummaryMetrics run_scenario_batch(
    const CadastralRegistry& reg,
    const EntitySoA& soa,
    const std::vector<int>& scenario_ids,
    int num_workers,
    bool collect_sentinel_traces);

std::vector<double> run_ecosystem_benchmarks(
    const CadastralRegistry& reg,
    const EntitySoA& soa);

}  // namespace catasto
