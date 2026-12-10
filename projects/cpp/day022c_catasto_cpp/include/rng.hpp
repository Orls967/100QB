#pragma once

#include <cstdint>
#include <string>

namespace catasto {

struct SplitMix64 {
    uint64_t state;
    explicit SplitMix64(uint64_t seed) : state(seed) {}
    uint64_t next();
};

struct Xoshiro256PP {
    uint64_t s[4];
    explicit Xoshiro256PP(uint64_t seed);
    uint64_t next();
    double uniform_u01();
    double uniform_range(double lo, double hi);
    double normal01();
    double lognormal(double mu, double sigma);
    double exponential(double rate);
    double gamma(double shape, double scale);
    double beta(double alpha, double beta_p);
    double weibull(double shape, double scale);
    double lomax(double alpha, double scale);
    int poisson(double lambda);
    int categorical(const double* probs, int n);
};

uint64_t fnv1a64_init();
uint64_t fnv1a64_update(uint64_t h, const char* data, std::size_t len);
uint64_t fnv1a64_update_str(uint64_t h, const std::string& s);
uint64_t hash_pair_u64(uint32_t i, uint32_t j, uint32_t scenario_id);
double pair_hash_noise(uint32_t i, uint32_t j, uint32_t scenario_id);

#if defined(__clang__) || defined(__GNUC__)
__attribute__((noinline))
#endif
double mul_no_fma(double a, double b, double c);

std::string fmt_fixed(double v, int decimals);
std::string fmt_sci(double v, int sig_digits);
std::string hex_u64(uint64_t v);

}  // namespace catasto
