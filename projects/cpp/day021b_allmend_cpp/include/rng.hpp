#pragma once
#include <cstdint>
#include <string>

namespace allmend {

constexpr uint64_t FNV1A_OFFSET_BASIS = 14695981039346656037ULL;
constexpr uint64_t FNV1A_PRIME = 1099511628211ULL;

struct FNV1a {
    uint64_t state = FNV1A_OFFSET_BASIS;
    void write_bytes(const char* data, size_t len) noexcept;
    void write_str(const std::string& s) noexcept;
    uint64_t sum64() const noexcept { return state; }
    std::string hex() const;
};

uint64_t fnv1a_bytes(const char* data, size_t len) noexcept;
uint64_t splitmix64_step(uint64_t& state) noexcept;
uint64_t splitmix64_hash(uint64_t x) noexcept;
double pair_noise(uint64_t i, uint64_t j, uint64_t scenario_id) noexcept;

struct Xoshiro256pp {
    uint64_t s[4]{};
    explicit Xoshiro256pp(uint64_t seed) noexcept;
    uint64_t next_u64() noexcept;
    double next_double() noexcept;
    double normal() noexcept;
    int poisson(double lambda) noexcept;
    double gamma(double shape, double scale) noexcept;
    double beta(double alpha, double beta_p) noexcept;
    double weibull(double shape, double scale) noexcept;
};

void append_i64(std::string& out, int64_t v);
void append_fixed(std::string& out, double v, int decimals);

} // namespace allmend
