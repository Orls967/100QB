#pragma once

#include <cstddef>
#include <vector>

#include "materials.hpp"
#include "rng.hpp"

namespace zunft {

// Implements SIM-14 core mechanism TransferMasterSkill.
void TransferMasterSkill(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<WorkshopState>& states,
    SkillRegime skill_reg,
    CapacityLevel cap,
    DisruptionProfile disruption,
    PolicyId pol);

} // namespace zunft
