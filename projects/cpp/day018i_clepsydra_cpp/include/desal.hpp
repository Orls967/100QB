#pragma once

#include "ecosystems.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <array>
#include <cstdint>

namespace clepsydra {

struct FederationState {
    std::array<std::int64_t, NUM_ECOSYSTEMS> tank_water{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> battery_energy{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> brine_stock{};
    std::array<double, NUM_ECOSYSTEMS> fouling_factor{};
    std::array<std::int32_t, NUM_ECOSYSTEMS> shortage_start_tick{};
    std::int64_t recovery_sum_ticks = 0;
    std::int64_t recovery_events = 0;
    std::int64_t pending_renewable_desal = 0;

    void reset(std::int64_t init_water_per_eco, std::int64_t init_energy_per_eco, std::int64_t init_brine_per_eco);
};

struct DesalStepOut {
    std::int64_t desalinated_water = 0;
    std::int64_t recycled_water = 0;
    std::int64_t produced_brine = 0;
    std::int64_t desal_energy_req = 0;
    std::int64_t treatment_energy_req = 0;
};

DesalStepOut ProduceAndStoreWater(
    std::size_t tick,
    const ScenarioParams& sc,
    const Registry& reg,
    const std::vector<EcosystemBenchmark>& eco_profiles,
    Xoshiro256Pp& rng,
    FederationState& state);

} // namespace clepsydra
