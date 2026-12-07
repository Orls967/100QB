#pragma once

#include "desal.hpp"
#include "ecosystems.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <array>
#include <cstdint>

namespace clepsydra {

struct EnergyStepOut {
    std::int64_t renewable_energy = 0;
    std::int64_t grid_energy = 0;
    std::int64_t consumed_energy = 0;
    std::int64_t curtailed_energy = 0;
    double energy_cost = 0.0;
};

EnergyStepOut ScheduleEnergyStep(
    std::size_t tick,
    const ScenarioParams& sc,
    const Registry& reg,
    const std::array<double, NUM_CLUSTERS>& cluster_energy_shock,
    const DesalStepOut& desal_out,
    std::int64_t brine_process_energy,
    Xoshiro256Pp& rng,
    FederationState& state);

} // namespace clepsydra
