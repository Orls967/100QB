#pragma once

#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <array>
#include <cstdint>

namespace taxis {

struct RollingResult {
    int64_t failed_ts = 0;
    int64_t withdrawn_maint = 0;
    int64_t restored_ts = 0;
    int64_t standby_cost_unit = 0;
    double util_ratio_sum = 0.0;
};

RollingResult rotate_trainsets(
    Xoshiro256PP& prng,
    int tick,
    uint8_t disruption,
    const PolicyConfig& pol,
    const std::array<int64_t, kNumClusters>& active_services,
    std::array<int64_t, kNumClusters>& serviceable_ts,
    std::array<int64_t, kNumClusters>& maint_queue,
    int64_t& hub_spare_pool
);

} // namespace taxis
