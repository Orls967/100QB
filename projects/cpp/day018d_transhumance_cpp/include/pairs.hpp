#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "registry.hpp"

namespace transhumance {

constexpr std::size_t BITMAP_WORDS = (NUM_ENTITIES * NUM_ENTITIES + 63) / 64;

struct WorkerScratch {
    std::vector<std::uint64_t> visited;
    std::vector<double> migr_drive;
    std::vector<double> barrier_sens;
    std::vector<double> hab_quality;
    std::vector<std::size_t> eco_id;

    static WorkerScratch create(const Registry& reg);
};

struct PairSummary {
    std::size_t expected_pairs = DIRECTED_PAIRS;
    std::size_t observed_pairs = 0;
    std::size_t missing_pairs = 0;
    std::size_t self_pairs = 0;
    double score_sum = 0.0;
    std::array<std::size_t, 6> route_counts{};
};

// Implements SIM-14 core mechanism EvaluateAllPairs with zero heap allocations.
PairSummary EvaluateAllPairs(
    const Registry& reg,
    WorkerScratch& ws,
    std::size_t scenario_id,
    std::size_t hole_i = NUM_ENTITIES,
    std::size_t hole_j = NUM_ENTITIES);

} // namespace transhumance
