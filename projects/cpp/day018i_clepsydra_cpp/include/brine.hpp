#pragma once

#include "desal.hpp"
#include "scenarios.hpp"

#include <cstdint>

namespace clepsydra {

struct BrineStepOut {
    std::int64_t discharged_brine = 0;
    std::int64_t processed_brine = 0;
    std::int64_t process_energy_req = 0;
    std::int64_t outfall_violations = 0;
};

BrineStepOut ScheduleBrineStep(
    std::size_t tick,
    const ScenarioParams& sc,
    FederationState& state);

} // namespace clepsydra
