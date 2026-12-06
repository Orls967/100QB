#pragma once

#include <cstddef>
#include <cstdint>

#include "movement.hpp"

namespace transhumance {

struct HabitatState {
    std::int64_t init_area = 0;
    std::int64_t current_area = 0;
    std::int64_t restored_area = 0;
    std::int64_t lost_area = 0;
    double connectivity_ratio = 0.72;
    double fragmentation_index = 0.28;

    std::int64_t habitat_ledger_residual() const;
};

HabitatState init_habitat_state(CapacityLevel cap);

// Implements SIM-14 core mechanism FragmentAndRestoreHabitat.
void FragmentAndRestoreHabitat(
    std::size_t tick,
    HabitatState& hab,
    DisruptionProfile disruption,
    PolicyId pol);

} // namespace transhumance
