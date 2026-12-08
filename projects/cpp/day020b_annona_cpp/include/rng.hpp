#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace annona::rng {

inline constexpr uint64_t kFNV1aOffsetBasis = 14695981039346656037ULL;
inline constexpr uint64_t kFNV1aPrime = 1099511628211ULL;

class FNV1a {
public:
    FNV1a() noexcept : state_(kFNV1aOffsetBasis) {}

    void write_bytes(const char* data, std::size_t len) noexcept;
    void write_string(const std::string& s) noexcept;
    uint64_t sum64() const noexcept { return state_; }
    std::string hex() const;

private:
    uint64_t state_;
};

uint64_t hash_bytes(const char* data, std::size_t len) noexcept;
uint64_t splitmix64_step(uint64_t& state) noexcept;
uint64_t splitmix64_hash(uint64_t x) noexcept;
double pair_noise(uint64_t i, uint64_t j, uint64_t scenario) noexcept;

class Xoshiro256pp {
public:
    explicit Xoshiro256pp(uint64_t seed) noexcept;

    uint64_t next_u64() noexcept;
    double next_double() noexcept;
    double next_normal() noexcept;
    int poisson(double lambda) noexcept;
    double gamma(double shape, double scale) noexcept;
    double beta(double alpha, double beta_p) noexcept;
    double weibull(double shape, double scale) noexcept;
    double lognormal(double mu, double sigma) noexcept;
    int categorical(const double* weights, int count) noexcept;

private:
    uint64_t s_[4];
};

} // namespace annona::rng
