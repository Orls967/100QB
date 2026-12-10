#include "rng.hpp"
#include <cmath>
#include <cstdio>

namespace symposion {

static inline uint64_t rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t SplitMix64::next() {
    uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

Xoshiro256PP::Xoshiro256PP(uint64_t seed) {
    SplitMix64 sm(seed);
    s[0] = sm.next();
    s[1] = sm.next();
    s[2] = sm.next();
    s[3] = sm.next();
}

uint64_t Xoshiro256PP::next() {
    const uint64_t result = rotl64(s[0] + s[3], 23) + s[0];
    const uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = rotl64(s[3], 45);
    return result;
}

double Xoshiro256PP::uniform01() {
    // 53-bit precision in (0, 1)
    const uint64_t u = next() >> 11;
    return (static_cast<double>(u) + 0.5) * (1.0 / 9007199254740992.0);
}

double Xoshiro256PP::normal01() {
    if (has_spare_) {
        has_spare_ = false;
        return spare_;
    }
    double u1 = 0.0, u2 = 0.0, s2 = 0.0;
    do {
        u1 = 2.0 * uniform01() - 1.0;
        u2 = 2.0 * uniform01() - 1.0;
        s2 = u1 * u1 + u2 * u2;
    } while (s2 >= 1.0 || s2 <= 0.0);
    const double mul = std::sqrt(-2.0 * std::log(s2) / s2);
    spare_ = u2 * mul;
    has_spare_ = true;
    return u1 * mul;
}

double Xoshiro256PP::gamma_sample(double alpha) {
    if (alpha <= 0.0) return 0.0;
    if (alpha < 1.0) {
        const double u = uniform01();
        return gamma_sample(alpha + 1.0) * std::pow(u, 1.0 / alpha);
    }
    const double d = alpha - 1.0 / 3.0;
    const double c = 1.0 / std::sqrt(9.0 * d);
    for (;;) {
        const double x = normal01();
        const double v_base = 1.0 + c * x;
        if (v_base <= 0.0) continue;
        const double v = v_base * v_base * v_base;
        const double u = uniform01();
        const double x2 = x * x;
        if (u < 1.0 - 0.0331 * x2 * x2) return d * v;
        if (std::log(u) < 0.5 * x2 + d * (1.0 - v + std::log(v))) return d * v;
    }
}

uint64_t Xoshiro256PP::poisson_sample(double lambda) {
    if (lambda <= 0.0) return 0;
    if (lambda < 30.0) {
        const double l = std::exp(-lambda);
        uint64_t k = 0;
        double p = 1.0;
        do {
            k++;
            p *= uniform01();
        } while (p > l);
        return k - 1;
    }
    // Atkinson / PTRS rejection
    const double slam = std::sqrt(lambda);
    const double loglam = std::log(lambda);
    const double b = 0.931 + 2.53 * slam;
    const double a = -0.059 + 0.02483 * b;
    const double inv_alpha = 1.1239 + 1.1328 / (b - 3.4);
    const double vr = 0.9277 - 3.6224 / (b - 2.0);
    for (;;) {
        const double u = uniform01() - 0.5;
        const double v = uniform01();
        const double us = 0.5 - std::abs(u);
        const double kf = std::floor((2.0 * a / us + b) * u + lambda + 0.43);
        if (kf < 0.0) continue;
        const uint64_t k = static_cast<uint64_t>(kf);
        if (us >= 0.07 && v <= vr) return k;
        if (us < 0.013 && v > us) continue;
        if ((std::log(v) + std::log(inv_alpha) - std::log(a / (us * us) + b)) <=
            (-lambda + kf * loglam - std::lgamma(kf + 1.0))) {
            return k;
        }
    }
}

double Xoshiro256PP::ncx2_sample(double df, double nonc) {
    if (nonc <= 0.0) return 2.0 * gamma_sample(0.5 * df);
    const uint64_t n = poisson_sample(0.5 * nonc);
    const double total_df = df + 2.0 * static_cast<double>(n);
    if (total_df <= 0.0) return 0.0;
    return 2.0 * gamma_sample(0.5 * total_df);
}

uint64_t derive_seed(uint64_t base, uint64_t salt1, uint64_t salt2) {
    SplitMix64 sm(base ^ (salt1 * 0x9E3779B97F4A7C15ULL));
    uint64_t x = sm.next() ^ (salt2 * 0xBF58476D1CE4E5B9ULL);
    SplitMix64 sm2(x);
    return sm2.next();
}

uint64_t fnv1a_64(const uint8_t* data, size_t len) {
    uint64_t h = 0xcbf29ce484222325ULL;
    for (size_t i = 0; i < len; ++i) {
        h ^= static_cast<uint64_t>(data[i]);
        h *= 0x100000001b3ULL;
    }
    return h;
}

std::string fmt_double(double v, int prec) {
    char buf[64];
    if (std::abs(v) < 1e-12) v = 0.0;
    std::snprintf(buf, sizeof(buf), "%.*e", prec, v);
    return std::string(buf);
}

} // namespace symposion
