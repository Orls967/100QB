#pragma once

#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <array>
#include <cstdint>

namespace taxis {

struct DelayResult {
    int64_t primary_delay = 0;
    int64_t propagated_delay = 0;
    int64_t absorbed_delay = 0;
    int64_t recovered_delay = 0;
    int64_t on_time_services = 0;
    int64_t total_services = 0;
};

DelayResult propagate_delay_across_dependencies(
    Xoshiro256PP& prng,
    int tick,
    uint8_t delay_regime,
    uint8_t disruption,
    const PolicyConfig& pol,
    const std::array<int64_t, kNumClusters>& serviceable_ts,
    const std::array<double, kNumClusters>& crew_avail,
    std::array<int64_t, kNumClusters>& cluster_delay
);

} // namespace taxis
