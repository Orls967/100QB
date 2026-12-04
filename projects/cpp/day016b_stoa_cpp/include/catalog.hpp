#pragma once

#include "rng.hpp"
#include "types.hpp"
#include <array>
#include <cstdint>

namespace stoa {

class CatalogSync {
public:
    void reset(double base_drift_rate, int32_t sync_period);
    void apply_drift_step(int32_t step, Xoshiro256pp& rng, double disturbance_mult);
    int32_t reconcile_sync(int32_t step);
    bool is_phantom_hit(int32_t tier, Xoshiro256pp& rng) const;

    double current_drift(int32_t tier) const;
    int64_t total_syncs() const { return total_syncs_; }
    int64_t total_phantom_detected() const { return total_phantom_detected_; }

private:
    double base_drift_rate_ = 0.02;
    int32_t sync_period_ = 30;
    std::array<double, NUM_TITLE_TIERS> drift_{};
    int64_t total_syncs_ = 0;
    int64_t total_phantom_detected_ = 0;
};

} // namespace stoa
