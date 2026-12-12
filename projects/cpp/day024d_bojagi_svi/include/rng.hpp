#pragma once

#include <cstdint>
#include <utility>

namespace bojagi {

inline constexpr uint64_t kBojagiSeed = 2026121309ULL;

struct SplitMix64 {
    uint64_t state;
    explicit SplitMix64(uint64_t seed) noexcept : state(seed) {}
    uint64_t next() noexcept;
};

class Xoshiro256PP {
public:
    explicit Xoshiro256PP(uint64_t seed) noexcept;
    uint64_t next() noexcept;
    // Uniform 53-bit double strictly inside (0, 1).
    double uniform_open() noexcept;
    // Two independent standard normal N(0, 1) variates via Marsaglia polar method.
    std::pair<double, double> norm_pair() noexcept;
    // One standard normal N(0, 1) variate using cached spare.
    double norm_single() noexcept;

private:
    uint64_t s_[4];
    bool has_spare_{false};
    double spare_{0.0};
};

// Deterministic stream seed mixer using SplitMix64 avalanche.
uint64_t mix_stream_seed(uint64_t base_seed, uint64_t tag, uint64_t idx1, uint64_t idx2 = 0, uint64_t idx3 = 0) noexcept;

}  // namespace bojagi
