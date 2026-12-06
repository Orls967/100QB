#pragma once

#include "registry.hpp"
#include "scenarios.hpp"

#include <array>
#include <cstdint>

namespace taxis {

constexpr int kBitmapBits = kNumEntities * kNumEntities;
constexpr int kBitmapWords = (kBitmapBits + 63) / 64;

enum class PairReason : uint8_t {
    NoProcessRoute = 0,
    SharedSlot = 1,
    TrainsetRotation = 2,
    CrewDependency = 3,
    PassengerConnection = 4,
    DelayContagion = 5,
};

struct PairAuditResult {
    int64_t expected_pairs = kDirectedPairs;
    int64_t observed_pairs = 0;
    int64_t missing_pairs = 0;
    int64_t self_pairs = 0;
    int64_t slot_count = 0;
    int64_t rotation_count = 0;
    int64_t crew_count = 0;
    int64_t conn_count = 0;
    int64_t contagion_count = 0;
    int64_t no_route_count = 0;
    double score_sum = 0.0;
};

struct PairWorkspace {
    std::array<uint64_t, kBitmapWords> bitmap{};
    std::array<double, kNumClusters> cluster_delay{};
    std::array<double, kNumClusters> cluster_util{};

    void reset_bitmap() { bitmap.fill(0ULL); }
};

PairAuditResult evaluate_all_pairs(
    PairWorkspace& ws,
    const Registry& reg,
    uint32_t sc_id,
    const PolicyConfig& pol,
    uint8_t disruption,
    int inject_hole_idx = -1
);

} // namespace taxis
