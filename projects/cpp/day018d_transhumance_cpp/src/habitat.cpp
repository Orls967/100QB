#include "habitat.hpp"

#include <algorithm>

namespace transhumance {

std::int64_t HabitatState::habitat_ledger_residual() const {
    std::int64_t lhs = init_area + restored_area;
    std::int64_t rhs = lost_area + current_area;
    return lhs - rhs;
}

HabitatState init_habitat_state(CapacityLevel cap) {
    std::int64_t area = static_cast<std::int64_t>(1800.0 * capacity_multiplier(cap));
    HabitatState h;
    h.init_area = area;
    h.current_area = area;
    h.connectivity_ratio = 0.72;
    h.fragmentation_index = 0.28;
    return h;
}

void FragmentAndRestoreHabitat(
    std::size_t tick,
    HabitatState& hab,
    DisruptionProfile disruption,
    PolicyId pol) {
    // Periodic habitat fragmentation
    std::int64_t loss = 0;
    if (tick % 18 == 0 && hab.current_area > 400) {
        loss = 2;
    }
    if (disruption == DisruptionProfile::D4HabitatClearing && tick >= 210 && tick < 420 && tick % 6 == 0) {
        loss += 4;
    }
    if (disruption == DisruptionProfile::D7FireClosure && tick >= 120 && tick < 150) {
        loss += 3;
    }
    loss = std::min(loss, hab.current_area);
    hab.current_area -= loss;
    hab.lost_area += loss;

    // Restoration via stepping stones (POL_4) or baseline management
    std::int64_t restore = 0;
    if (pol == PolicyId::Pol4StepStones && tick >= 30 && tick % 8 == 0) {
        restore = 5;
    } else if (tick % 24 == 0) {
        restore = 2;
    }
    hab.current_area += restore;
    hab.restored_area += restore;

    double area_ratio = static_cast<double>(hab.current_area) / static_cast<double>(std::max<std::int64_t>(1, hab.init_area));
    double barrier_pen = (pol == PolicyId::Pol2RoadFence) ? 0.10 : 0.0;
    double step_bonus = (pol == PolicyId::Pol4StepStones) ? 0.09 : 0.0;
    hab.connectivity_ratio = std::clamp(0.72 * area_ratio - barrier_pen + step_bonus, 0.20, 0.98);
    hab.fragmentation_index = 1.0 - hab.connectivity_ratio;
}

} // namespace transhumance
