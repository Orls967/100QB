#include "rng.h"
#include <math.h>
#include <stdio.h>

static inline uint64_t rotl64(const uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t cr_splitmix64(uint64_t *state) {
    uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void cr_rng_seed(cr_rng_t *rng, uint64_t seed) {
    uint64_t st = seed;
    rng->s[0] = cr_splitmix64(&st);
    rng->s[1] = cr_splitmix64(&st);
    rng->s[2] = cr_splitmix64(&st);
    rng->s[3] = cr_splitmix64(&st);
    if ((rng->s[0] | rng->s[1] | rng->s[2] | rng->s[3]) == 0ULL) {
        rng->s[0] = 0x9e3779b97f4a7c15ULL;
    }
}

uint64_t cr_rng_next(cr_rng_t *rng) {
    const uint64_t result = rotl64(rng->s[0] + rng->s[3], 23) + rng->s[0];
    const uint64_t t = rng->s[1] << 17;
    rng->s[2] ^= rng->s[0];
    rng->s[3] ^= rng->s[1];
    rng->s[1] ^= rng->s[2];
    rng->s[0] ^= rng->s[3];
    rng->s[2] ^= t;
    rng->s[3] = rotl64(rng->s[3], 45);
    return result;
}

double cr_rng_u01(cr_rng_t *rng) {
    uint64_t r = cr_rng_next(rng);
    return ((double)(r >> 11) + 0.5) * (1.0 / 9007199254740992.0);
}

double cr_rng_normal(cr_rng_t *rng) {
    double u1 = cr_rng_u01(rng);
    double u2 = cr_rng_u01(rng);
    if (u1 < 1e-12) u1 = 1e-12;
    return sqrt(-2.0 * log(u1)) * cos(6.28318530717958647692 * u2);
}

int32_t cr_rng_poisson(cr_rng_t *rng, double lambda) {
    if (lambda <= 0.0) return 0;
    if (lambda < 30.0) {
        double l = exp(-lambda);
        int32_t k = 0;
        double p = 1.0;
        do {
            k++;
            p *= cr_rng_u01(rng);
        } while (p > l && k < 500);
        return k - 1;
    }
    double z = cr_rng_normal(rng);
    double val = lambda + sqrt(lambda) * z + 0.5;
    if (val < 0.0) return 0;
    return (int32_t)val;
}

double cr_rng_lognormal(cr_rng_t *rng, double mu_log, double sigma_log) {
    double z = cr_rng_normal(rng);
    return exp(mu_log + sigma_log * z);
}

static double gamma_sample(cr_rng_t *rng, double a) {
    if (a < 1.0) {
        double u = cr_rng_u01(rng);
        return gamma_sample(rng, a + 1.0) * pow(u, 1.0 / a);
    }
    double d = a - 1.0 / 3.0;
    double c = 1.0 / sqrt(9.0 * d);
    for (int iter = 0; iter < 1000; ++iter) {
        double x = cr_rng_normal(rng);
        double v = 1.0 + c * x;
        if (v <= 0.0) continue;
        v = v * v * v;
        double u = cr_rng_u01(rng);
        if (u < 1.0 - 0.0331 * (x * x) * (x * x)) return d * v;
        if (log(u) < 0.5 * x * x + d * (1.0 - v + log(v))) return d * v;
    }
    return d;
}

double cr_rng_beta(cr_rng_t *rng, double alpha, double beta) {
    double ga = gamma_sample(rng, alpha);
    double gb = gamma_sample(rng, beta);
    double s = ga + gb;
    if (s <= 1e-15) return 0.5;
    return ga / s;
}

int32_t cr_rng_discrete(cr_rng_t *rng, const double *probs, int32_t n) {
    double u = cr_rng_u01(rng);
    double acc = 0.0;
    for (int32_t i = 0; i < n - 1; ++i) {
        acc += probs[i];
        if (u <= acc) return i;
    }
    return n - 1;
}

uint64_t cr_fnv1a_bytes(const void *data, size_t len, uint64_t init) {
    const uint8_t *p = (const uint8_t *)data;
    uint64_t h = init ? init : 14695981039346656037ULL;
    for (size_t i = 0; i < len; ++i) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t cr_fnv1a_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0ULL;
    uint64_t h = 14695981039346656037ULL;
    uint8_t buf[8192];
    size_t n = 0;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        h = cr_fnv1a_bytes(buf, n, h);
    }
    fclose(fp);
    return h;
}
