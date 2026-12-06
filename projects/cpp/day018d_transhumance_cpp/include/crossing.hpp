#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "movement.hpp"
#include "rng.hpp"

namespace transhumance {

struct CrossingStats {
    std::int64_t traffic_delay_ticks = 0;
    std::int64_t traffic_diversion_units = 0;
    double structure_util_accum = 0.0;
    std::size_t structure_samples = 0;
};

// Implements SIM-14 core mechanism ResolveRoadCrossings.
void ResolveRoadCrossings(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<EcoCorridorState>& states,
    TrafficRegime traffic,
    CapacityLevel cap,
    DisruptionProfile disruption,
    PolicyId pol,
    CrossingStats& cstats);

} // namespace transhumance
