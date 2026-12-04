#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <string_view>

namespace stoa {

constexpr uint64_t FNV1A_OFFSET = 14695981039346656037ULL;
constexpr uint64_t FNV1A_PRIME = 1099511628211ULL;

class SplitMix64 {
public:
    explicit SplitMix64(uint64_t seed) : state_(seed) {}

    uint64_t next_u64();

private:
    uint64_t state_;
};

class Xoshiro256pp {
public:
    explicit Xoshiro256pp(uint64_t seed);

    uint64_t next_u64();
    double uniform_01();
    double uniform_range(double lo, double hi);
    double exp_sample(double rate);
    double normal_sample();
    int32_t next_int(int32_t lo, int32_t hi);

private:
    std::array<uint64_t, 4> s_{};
    bool has_spare_ = false;
    double spare_ = 0.0;
};

class ZipfSampler {
public:
    ZipfSampler() = default;
    void init(int32_t n_tiers, double alpha);
    int32_t sample_title(Xoshiro256pp& rng) const;
    double weight(int32_t tier) const;

private:
    int32_t n_tiers_ = 16;
    std::array<double, 16> cdf_{};
    std::array<double, 16> pmf_{};
};

// Deterministic math approximations (platform-consistent without libm divergence)
double det_exp(double x);
double det_log(double x);
double det_sqrt(double x);
double det_pow(double base, double exp_val);
uint64_t pair_mix_hash(int32_t i, int32_t j, int32_t scenario_id);

uint64_t fnv1a_bytes(const void* data, size_t len, uint64_t seed = FNV1A_OFFSET);
uint64_t fnv1a_str(std::string_view sv, uint64_t seed = FNV1A_OFFSET);
std::string hex_u64(uint64_t v);

} // namespace stoa
