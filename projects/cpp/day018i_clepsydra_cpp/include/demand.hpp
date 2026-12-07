#pragma once

#include "desal.hpp"
#include "ecosystems.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <array>
#include <cstdint>

namespace clepsydra {

struct DemandStepOut {
    std::int64_t delivered_water = 0;
    std::int64_t leakage_water = 0;
    std::int64_t unmet_demand = 0;
    double peak_demand = 0.0;
    double equity_gap = 0.0;
    double tanker_cost = 0.0;
    double storage_util_ratio = 0.0;
};

DemandStepOut AllocateSeasonalDemand(
    std::size_t tick,
    const ScenarioParams& sc,
    const Registry& reg,
    const std::vector<EcosystemBenchmark>& eco_profiles,
    const std::array<double, NUM_CLUSTERS>& cluster_demand_shock,
    Xoshiro256Pp& rng,
    FederationState& state);

} // namespace clepsydra
