#pragma once
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include <array>
#include <cstdint>

namespace agora {

struct SlotTickOutcome {
    int64_t released_slots;
    int64_t allocated_slots;
    int64_t withdrawn_slots;
    double slot_utilization;
    double setup_disruption;
    double location_match_quality;
};

SlotTickOutcome AllocateStallSlots(
    std::size_t tick,
    const ScenarioConfig& sc,
    std::array<int64_t, kNumClusters>& vacant_slots,
    const std::array<int64_t, kNumClusters>& valid_permits,
    Xoshiro256Pp& rng
);

} // namespace agora
