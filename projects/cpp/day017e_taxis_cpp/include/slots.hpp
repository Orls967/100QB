#pragma once

#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <array>
#include <cstdint>

namespace taxis {

struct SlotAllocResult {
    int64_t arrived_load = 0;
    int64_t carried_load = 0;
    int64_t abandoned_load = 0;
    int64_t stranded_load = 0;
    int64_t conn_attempts = 0;
    int64_t conn_success = 0;
    double slot_util_sum = 0.0;
    std::array<int64_t, kNumClusters> carried_per_cluster{};
    std::array<int64_t, kNumClusters> active_services{};
};

double rule_priority_score(uint8_t rule, int64_t commuter_q, int64_t freight_q, int64_t cluster_delay, int64_t serviceable_ts, double crew_avail);

void demand_lambda(uint8_t regime, int tick, int cluster, double& lambda_out, double& commuter_share_out);

SlotAllocResult allocate_track_slots(
    Xoshiro256PP& prng,
    int tick,
    uint8_t demand_regime,
    uint8_t disruption,
    uint8_t rule,
    const PolicyConfig& pol,
    const std::array<int64_t, kNumClusters>& base_slot_cap,
    const std::array<int64_t, kNumClusters>& serviceable_ts,
    const std::array<double, kNumClusters>& crew_avail,
    const std::array<int64_t, kNumClusters>& cluster_delay,
    std::array<int64_t, kNumClusters>& commuter_q,
    std::array<int64_t, kNumClusters>& freight_q
);

} // namespace taxis
