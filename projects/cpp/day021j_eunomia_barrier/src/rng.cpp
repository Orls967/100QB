#include "rng.hpp"

#include <cmath>

namespace eunomia {

namespace {
constexpr double kInvSqrt2 = 0.70710678118654752440;
constexpr double kInvSqrt2Pi = 0.39894228040143267794;

inline uint64_t rotl(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}
}  // namespace

uint64_t SplitMix64::next() {
    uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

Xoshiro256PP::Xoshiro256PP(uint64_t seed) {
    SplitMix64 sm(seed);
    s[0] = sm.next();
    s[1] = sm.next();
    s[2] = sm.next();
    s[3] = sm.next();
}

uint64_t Xoshiro256PP::next_u64() {
    const uint64_t result = rotl(s[0] + s[3], 23) + s[0];
    const uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl(s[3], 45);
    return result;
}

double Xoshiro256PP::next_uniform() {
    // Map to (0, 1) strictly away from 0 and 1.
    const uint64_t u = next_u64() >> 11;
    return (static_cast<double>(u) + 0.5) * 0x1.0p-53;
}

double Xoshiro256PP::next_normal() {
    while (true) {
        const double u1 = 2.0 * next_uniform() - 1.0;
        const double u2 = 2.0 * next_uniform() - 1.0;
        const double r2 = u1 * u1 + u2 * u2;
        if (r2 > 0.0 && r2 < 1.0) {
            const double scale = std::sqrt(-2.0 * std::log(r2) / r2);
            return u1 * scale;
        }
    }
}

uint64_t derive_seed(uint64_t base_seed, uint64_t task_id, uint64_t rep_id) {
    SplitMix64 sm(base_seed ^ (task_id * 0x9e3779b97f4a7c15ULL));
    uint64_t h = sm.next() ^ (rep_id * 0xbf58476d1ce4e5b9ULL);
    SplitMix64 sm2(h);
    return sm2.next();
}

double norm_cdf(double x) {
    return 0.5 * std::erfc(-x * kInvSqrt2);
}

double norm_pdf(double x) {
    return kInvSqrt2Pi * std::exp(-0.5 * x * x);
}

}  // namespace eunomia
