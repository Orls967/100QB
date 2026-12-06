#pragma once

#include <cstddef>
#include <vector>

#include "materials.hpp"
#include "rng.hpp"

namespace zunft {

void step_heritage_decay(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<WorkshopState>& states,
    DisruptionProfile disruption,
    PolicyId pol);

} // namespace zunft
