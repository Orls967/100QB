#include "rng.h"
#include <math.h>

static inline uint64_t kl_rotl64(const uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t kl_splitmix64(uint64_t *state) {
    uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void kl_rng_seed(kl_rng_t *rng, uint64_t seed) {
    uint64_t st = seed;
    rng->s[0] = kl_splitmix64(&st);
    rng->s[1] = kl_splitmix64(&st);
    rng->s[2] = kl_splitmix64(&st);
    rng->s[3] = kl_splitmix64(&st);
}

uint64_t kl_rng_next(kl_rng_t *rng) {
    const uint64_t result = kl_rotl64(rng->s[0] + rng->s[3], 23) + rng->s[0];
    const uint64_t t = rng->s[1] << 17;
    rng->s[2] ^= rng->s[0];
    rng->s[3] ^= rng->s[1];
    rng->s[1] ^= rng->s[2];
    rng->s[0] ^= rng->s[3];
    rng->s[2] ^= t;
    rng->s[3] = kl_rotl64(rng->s[3], 45);
    return result;
}

double kl_rng_uniform01(kl_rng_t *rng) {
    return (double)(kl_rng_next(rng) >> 11) * (1.0 / 9007199254740992.0);
}

double kl_rng_normal01(kl_rng_t *rng) {
    double u1 = kl_rng_uniform01(rng);
    double u2 = kl_rng_uniform01(rng);
    if (u1 < 1e-12) u1 = 1e-12;
    return sqrt(-2.0 * log(u1)) * cos(6.28318530717958647692 * u2);
}

double kl_rng_gamma(kl_rng_t *rng, double alpha) {
    if (alpha <= 0.0) return 1.0;
    if (alpha < 1.0) {
        double u = kl_rng_uniform01(rng);
        if (u < 1e-12) u = 1e-12;
        return kl_rng_gamma(rng, alpha + 1.0) * pow(u, 1.0 / alpha);
    }
    double d = alpha - (1.0 / 3.0);
    double c = 1.0 / sqrt(9.0 * d);
    for (int iter = 0; iter < 64; iter++) {
        double x = kl_rng_normal01(rng);
        double v = 1.0 + c * x;
        if (v <= 0.0) continue;
        v = v * v * v;
        double u = kl_rng_uniform01(rng);
        if (u < 1.0 - 0.0331 * (x * x) * (x * x)) return d * v;
        if (u < 1e-12) u = 1e-12;
        if (log(u) < 0.5 * x * x + d * (1.0 - v + log(v))) return d * v;
    }
    return d;
}

double kl_rng_beta(kl_rng_t *rng, double alpha, double beta) {
    double x = kl_rng_gamma(rng, alpha);
    double y = kl_rng_gamma(rng, beta);
    if (x + y <= 0.0) return 0.5;
    return x / (x + y);
}

double kl_rng_lognormal(kl_rng_t *rng, double mu_log, double sigma_log) {
    return exp(mu_log + sigma_log * kl_rng_normal01(rng));
}

double kl_rng_weibull(kl_rng_t *rng, double k, double lambda) {
    double u = kl_rng_uniform01(rng);
    if (u < 1e-12) u = 1e-12;
    if (u > 1.0 - 1e-12) u = 1.0 - 1e-12;
    return lambda * pow(-log(1.0 - u), 1.0 / k);
}

uint64_t kl_derive_seed(uint64_t base, uint64_t a, uint64_t b, uint64_t c) {
    uint64_t st = base ^ (a * 0x9e3779b97f4a7c15ULL);
    st = kl_splitmix64(&st) ^ (b * 0xbf58476d1ce4e5b9ULL);
    st = kl_splitmix64(&st) ^ (c * 0x94d049bb133111ebULL);
    return kl_splitmix64(&st);
}

uint64_t kl_fnv1a64(const void *data, size_t len, uint64_t basis) {
    const uint8_t *p = (const uint8_t *)data;
    uint64_t h = basis;
    for (size_t i = 0; i < len; i++) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}
