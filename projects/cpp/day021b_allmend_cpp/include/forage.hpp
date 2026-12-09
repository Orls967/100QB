#pragma once
#include <cstdint>

namespace allmend {

struct CapacityProfile {
    int64_t init_forage_unit;
    int64_t max_forage_cap;
    int64_t winter_hay_cap;
    int64_t water_flow_cap;
    int64_t base_patrol_slot;
};

CapacityProfile capacity_profile(uint8_t cap_level, uint8_t policy, bool placebo_zero) noexcept;
bool is_disruption_active(uint8_t disr, int tick) noexcept;
double cluster_drought_multiplier(uint8_t disr, uint8_t grow_regime, int cluster, int tick) noexcept;
double hay_reserve_buffer_factor(uint8_t disr, uint8_t policy, bool placebo_zero, int tick) noexcept;

} // namespace allmend
