#pragma once

#include <cstddef>
#include <vector>

#include "materials.hpp"
#include "rng.hpp"

namespace zunft {

double rule_priority_score(
    OperationRule rule,
    std::size_t eco_id,
    std::int64_t backlog,
    std::int64_t mat_stock,
    std::int64_t skill_hrs,
    double budget);

// Implements SIM-14 core mechanism SequenceRestorationQueue.
void SequenceRestorationQueue(
    Xoshiro256Pp& g,
    std::size_t tick,
    std::vector<WorkshopState>& states,
    OperationRule rule,
    CapacityLevel cap,
    DisruptionProfile disruption,
    PolicyId pol);

} // namespace zunft
