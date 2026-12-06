#pragma once

#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <array>
#include <cstdint>

namespace taxis {

struct CrewResult {
    int64_t overtime_unit = 0;
    double mean_crew_avail = 0.0;
};

CrewResult rotate_crews(
    Xoshiro256PP& prng,
    int tick,
    uint8_t disruption,
    const PolicyConfig& pol,
    const std::array<int64_t, kNumClusters>& active_services,
    std::array<double, kNumClusters>& crew_avail,
    int64_t& relief_pool
);

} // namespace taxis
