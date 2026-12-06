#pragma once

#include <cstddef>
#include <vector>

#include "movement.hpp"
#include "rng.hpp"

namespace transhumance {

void step_population_dynamics(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<EcoCorridorState>& states);

} // namespace transhumance
