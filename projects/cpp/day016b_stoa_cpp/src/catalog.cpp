#include "catalog.hpp"
#include <algorithm>

namespace stoa {

void CatalogSync::reset(double base_drift_rate, int32_t sync_period) {
    base_drift_rate_ = base_drift_rate;
    sync_period_ = (sync_period < 1) ? 1 : sync_period;
    drift_.fill(0.0);
    total_syncs_ = 0;
    total_phantom_detected_ = 0;
}

void CatalogSync::apply_drift_step(int32_t step, Xoshiro256pp& rng, double disturbance_mult) {
    (void)step;
    double step_sigma = base_drift_rate_ * disturbance_mult;
    for (int32_t t = 0; t < NUM_TITLE_TIERS; ++t) {
        // Random walk biased slightly upward (unrecorded losses create phantom entries)
        double delta = (rng.uniform_01() - 0.36) * step_sigma;
        double next_d = drift_[static_cast<size_t>(t)] + delta;
        drift_[static_cast<size_t>(t)] = std::clamp(next_d, 0.0, 0.55);
    }
}

int32_t CatalogSync::reconcile_sync(int32_t step) {
    if (step % sync_period_ != 0) {
        return 0;
    }
    ++total_syncs_;
    int32_t corrected = 0;
    for (int32_t t = 0; t < NUM_TITLE_TIERS; ++t) {
        double d = drift_[static_cast<size_t>(t)];
        if (d > 0.02) {
            ++corrected;
        }
        // Sync corrects 85% of accumulated drift, leaving residual measurement lag
        drift_[static_cast<size_t>(t)] = d * 0.15;
    }
    total_phantom_detected_ += corrected;
    return corrected;
}

bool CatalogSync::is_phantom_hit(int32_t tier, Xoshiro256pp& rng) const {
    if (tier < 0 || tier >= NUM_TITLE_TIERS) return false;
    double p = drift_[static_cast<size_t>(tier)];
    return rng.uniform_01() < p;
}

double CatalogSync::current_drift(int32_t tier) const {
    if (tier < 0 || tier >= NUM_TITLE_TIERS) return 0.0;
    return drift_[static_cast<size_t>(tier)];
}

} // namespace stoa
