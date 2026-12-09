#pragma once
#include "pasture.hpp"
#include <cstdint>

namespace allmend {

struct PatrolStepInput {
    int tick;
    uint8_t disruption;
    uint8_t capacity;
    uint8_t policy;
    bool placebo_zero;
    bool is_summer;
    int64_t free_slots_before;
    int64_t trespass_herds;
};

struct PatrolStepOutput {
    int64_t opened_slots;
    int64_t patrol_used;
    int64_t no_show_idle_lost;
    int64_t winter_idle_lost;
    int64_t trespass_wait_inc;
    int64_t recovery_score;
};

PatrolStepOutput EnforceBordersAndPatrol(const PatrolStepInput& in, const PastureState& st);

} // namespace allmend
