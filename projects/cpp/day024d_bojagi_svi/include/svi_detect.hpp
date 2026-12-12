#pragma once

#include "svi_raw.hpp"

#include <array>

namespace bojagi {

struct NegInterval {
    double k_left;
    double k_right;
    bool open_left;
    bool open_right;
};

struct ButterflyDetectResult {
    int det_neg_R{0};
    int det_neg_in{0};
    int det_intervals{0};
    int det_intervals_in{0};
    int det_wing{0};
    double det_gmin{0.0};
    double det_k_gmin{0.0};
    int interval_count{0};
    std::array<NegInterval, 32> intervals{};
};

// Initialize precomputed u-space tables once (thread-safe via std::call_once).
void init_detector_tables() noexcept;

// Independent u-space butterfly detector (601-point scan + Brent min + Brent roots + closed wing limits).
// Performs zero heap allocations. Does NOT read grid enumeration results.
ButterflyDetectResult svi_butterfly_detect(const RawSVI& p, double k_min_grid, double k_max_grid) noexcept;

}  // namespace bojagi
