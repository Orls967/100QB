#pragma once
#include <cstdint>
#include <string>

namespace symposion {

struct SplitMix64 {
    uint64_t state;
    explicit SplitMix64(uint64_t seed) : state(seed) {}
    uint64_t next();
};

struct Xoshiro256PP {
    uint64_t s[4];
    explicit Xoshiro256PP(uint64_t seed);
    uint64_t next();
    double uniform01();
    double normal01();
    double gamma_sample(double alpha);
    uint64_t poisson_sample(double lambda);
    double ncx2_sample(double df, double nonc);

private:
    bool has_spare_ = false;
    double spare_ = 0.0;
};

uint64_t derive_seed(uint64_t base, uint64_t salt1, uint64_t salt2 = 0);
uint64_t fnv1a_64(const uint8_t* data, size_t len);
std::string fmt_double(double v, int prec = 12);

} // namespace symposion
