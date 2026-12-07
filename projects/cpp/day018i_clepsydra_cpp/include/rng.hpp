#pragma once

#include <cstdint>
#include <string>

namespace clepsydra {

inline constexpr std::uint64_t FNV1A_OFFSET = 14695981039346656037ULL;
inline constexpr std::uint64_t FNV1A_PRIME = 1099511628211ULL;

struct Fnv1a {
    std::uint64_t state = FNV1A_OFFSET;

    void update_bytes(const void* data, std::size_t len);
    void update_str(const std::string& s);
    void update_u64(std::uint64_t v);
    std::string hex() const;
};

struct SplitMix64 {
    std::uint64_t state;
    explicit SplitMix64(std::uint64_t seed) : state(seed) {}
    std::uint64_t next_u64();
};

struct Xoshiro256Pp {
    std::uint64_t s[4]{};
    bool has_spare = false;
    double spare = 0.0;

    explicit Xoshiro256Pp(std::uint64_t seed);
    std::uint64_t next_u64();
    double next_f64();
    double next_open01();
    double normal(double mean, double std_dev);
    double lognormal(double mu, double sigma);
    double gamma(double shape, double scale);
    double beta(double alpha, double beta_p);
    double weibull(double shape, double scale);
    int poisson(double lambda);
    std::size_t categorical(const double* weights, std::size_t n);
};

double pair_hash_noise(std::size_t i, std::size_t j, std::size_t scenario_id);
void append_f64(std::string& out, double val, int decimals);

} // namespace clepsydra
