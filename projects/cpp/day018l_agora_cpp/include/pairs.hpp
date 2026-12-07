#pragma once
#include "registry.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace agora {

struct WorkerScratch {
    std::vector<uint64_t> pair_bitmap;
    std::array<int64_t, kNumClusters> vacant_slots{};
    std::array<int64_t, kNumClusters> browsing_customers{};
    std::array<int64_t, kNumClusters> valid_permits{};

    WorkerScratch();
    void ClearBitmap();
    void MarkPair(std::size_t i, std::size_t j);
    bool IsMarked(std::size_t i, std::size_t j) const;
};

struct AllPairsResult {
    std::size_t observed_pairs;
    std::size_t missing_pairs;
    std::size_t self_pairs;
    double pair_flux_index;
    std::size_t shared_lane_count;
    std::size_t permit_link_count;
    std::size_t no_route_count;
};

AllPairsResult EvaluateAllPairs(
    const Registry& reg,
    std::size_t scenario_id,
    WorkerScratch& scratch,
    bool has_hole,
    std::size_t hole_i,
    std::size_t hole_j
);

} // namespace agora
