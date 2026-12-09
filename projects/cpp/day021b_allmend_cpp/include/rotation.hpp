#pragma once
#include "pasture.hpp"
#include <cstdint>

namespace allmend {

struct RotationQueueState {
    int64_t small_pending;
    int64_t large_pending;
    int64_t small_wait_accum;
    int64_t total_wait_accum;
};

struct RotationStepInput {
    int tick;
    uint8_t disruption;
    uint8_t graz_regime;
    uint8_t capacity;
    uint8_t rule;
    uint8_t policy;
    bool placebo_zero;
    int poisson_arrivals;
    double gamma_rot_scale;
    bool is_summer;
    int64_t avail_patrol_slots;
};

struct RotationStepOutput {
    int64_t scheduled_herds;
    int64_t admitted_herds;
    int64_t trespass_herds;
    int64_t slots_used_rotation;
    double water_stress_ratio;
    double access_gap_ratio;
    double priority_score;
};

double compute_rotation_priority(uint8_t rule, const PastureState& st, int tick) noexcept;
RotationStepOutput RotateHerdsAndWater(const RotationStepInput& in, RotationQueueState& q, const PastureState& st);

} // namespace allmend
