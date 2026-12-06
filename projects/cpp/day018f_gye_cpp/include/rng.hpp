#pragma once

#include <cstddef>
#include <cstdint>

namespace gye {

// Custom SplitMix64 seeder + xoshiro256++ PRNG (CPP-05, SLB-07).
// Self-contained transforms only; avoids STL random helpers and fused multiply-add.
class Rng {
public:
    explicit Rng(std::uint64_t seed) noexcept;

    std::uint64_t next_u64() noexcept;
    double uniform01() noexcept;
    double normal01() noexcept;
    double gamma(double shape, double scale) noexcept;
    double beta(double alpha, double beta_p) noexcept;
    double lognormal(double mu, double sigma) noexcept;
    std::size_t poisson(double lambda) noexcept;
    std::size_t categorical(const double* probs, std::size_t n) noexcept;

private:
    std::uint64_t s_[4]{};
    bool has_spare_ = false;
    double spare_ = 0.0;
};

std::uint64_t splitmix64_hash(std::uint64_t x) noexcept;
double pair_noise(std::size_t i, std::size_t j, std::size_t scenario_id) noexcept;

class Fnv1a {
public:
    static constexpr std::uint64_t kOffsetBasis = 14695981039346656037ULL;
    static constexpr std::uint64_t kPrime = 1099511628211ULL;

    void write_bytes(const void* data, std::size_t len) noexcept;
    void write_str(const char* s, std::size_t len) noexcept;
    void write_u64(std::uint64_t v) noexcept;
    std::uint64_t digest() const noexcept { return h_; }
    void hex(char out[17]) const noexcept;

private:
    std::uint64_t h_ = kOffsetBasis;
};

} // namespace gye
