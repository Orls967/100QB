#pragma once

#include <cstdint>

namespace eunomia {

struct SplitMix64 {
    uint64_t state;
    explicit SplitMix64(uint64_t seed) : state(seed) {}
    uint64_t next();
};

struct Xoshiro256PP {
    uint64_t s[4]{};
    explicit Xoshiro256PP(uint64_t seed);
    uint64_t next_u64();
    double next_uniform();
    double next_normal();
};

uint64_t derive_seed(uint64_t base_seed, uint64_t task_id, uint64_t rep_id);
double norm_cdf(double x);
double norm_pdf(double x);

}  // namespace eunomia
