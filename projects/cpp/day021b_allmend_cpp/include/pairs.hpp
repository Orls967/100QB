#pragma once
#include "registry.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace allmend {

constexpr size_t BITMAP_WORDS = (NUM_ENTITIES * NUM_ENTITIES + 63) / 64; // 16257

struct WorkerScratch {
    std::vector<uint64_t> bitmap;
    std::array<int64_t, 6> route_counts{};
    WorkerScratch() : bitmap(BITMAP_WORDS, 0ULL) {}
};

struct PairAuditResult {
    int64_t expected_pairs;
    int64_t observed_pairs;
    int64_t missing_pairs;
    int64_t self_pairs;
    int64_t rotation_links;
    int64_t border_trespasses;
    int64_t no_route_count;
    double coupling_score;
};

PairAuditResult EvaluateAllPairs(
    const Registry& reg,
    WorkerScratch& ws,
    uint64_t scenario_id,
    double depletion_ratio,
    int hole_i = -1,
    int hole_j = -1
);

} // namespace allmend
