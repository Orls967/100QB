#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace transhumance {

constexpr std::uint64_t FNV1A_OFFSET_BASIS = 14695981039346656037ULL;
constexpr std::uint64_t FNV1A_PRIME = 1099511628211ULL;

class Fnv1a {
public:
    Fnv1a() : state_(FNV1A_OFFSET_BASIS) {}
    void write_bytes(const void* data, std::size_t len);
    void write_str(const std::string& s);
    std::uint64_t finish() const { return state_; }
    std::string hex() const;

private:
    std::uint64_t state_;
};

std::uint64_t hash_bytes(const void* data, std::size_t len);
std::uint64_t splitmix64_step(std::uint64_t& state);
std::uint64_t splitmix64_hash(std::uint64_t x);
double pair_noise(std::size_t i, std::size_t j, std::size_t scenario);

class Xoshiro256Pp {
public:
    explicit Xoshiro256Pp(std::uint64_t seed);
    std::uint64_t next_u64();
    double next_f64();
    double next_normal();
    double next_gamma(double alpha);
    double next_beta(double alpha, double beta);
    std::int64_t next_poisson(double lambda);
    std::size_t next_categorical(const double* probs, std::size_t n);

private:
    std::uint64_t s_[4];
};

} // namespace transhumance
