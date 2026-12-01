#include "rng.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static uint64_t ng_rotl(const uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t ng_splitmix64(uint64_t *state) {
    uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void ng_rng_seed(NgXoshiro256 *rng, uint64_t seed) {
    uint64_t sm = seed ^ 0xA5A55A5A12345678ULL;
    rng->s[0] = ng_splitmix64(&sm);
    rng->s[1] = ng_splitmix64(&sm);
    rng->s[2] = ng_splitmix64(&sm);
    rng->s[3] = ng_splitmix64(&sm);
    if ((rng->s[0] | rng->s[1] | rng->s[2] | rng->s[3]) == 0ULL) {
        rng->s[0] = 0x1ULL;
    }
}

uint64_t ng_rng_next(NgXoshiro256 *rng) {
    const uint64_t result = ng_rotl(rng->s[1] * 5ULL, 7) * 9ULL;
    const uint64_t t = rng->s[1] << 17;

    rng->s[2] ^= rng->s[0];
    rng->s[3] ^= rng->s[1];
    rng->s[1] ^= rng->s[2];
    rng->s[0] ^= rng->s[3];

    rng->s[2] ^= t;
    rng->s[3] = ng_rotl(rng->s[3], 45);
    return result;
}

double ng_rng_uniform(NgXoshiro256 *rng) {
    const uint64_t u = ng_rng_next(rng) >> 11;
    return (double)u * (1.0 / 9007199254740992.0);
}

double ng_rng_signed_unit(NgXoshiro256 *rng) {
    return ng_rng_uniform(rng) * 2.0 - 1.0;
}

double ng_rng_normal(NgXoshiro256 *rng) {
    double u1 = ng_rng_uniform(rng);
    double u2 = ng_rng_uniform(rng);
    if (u1 < 1e-12) u1 = 1e-12;
    return sqrt(-2.0 * log(u1)) * cos(6.28318530717958647692 * u2);
}

uint64_t ng_fnv1a_init(void) {
    return 14695981039346656037ULL;
}

uint64_t ng_fnv1a_bytes(uint64_t h, const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    for (size_t i = 0; i < len; ++i) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t ng_fnv1a_u64(uint64_t h, uint64_t v) {
    return ng_fnv1a_bytes(h, &v, sizeof(v));
}

uint64_t ng_fnv1a_f64(uint64_t h, double v) {
    uint64_t bits = 0;
    if (v == 0.0) v = 0.0;
    memcpy(&bits, &v, sizeof(bits));
    return ng_fnv1a_u64(h, bits);
}

uint64_t ng_hash_file_fnv1a(const char *path, int *ok_out) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        if (ok_out) *ok_out = 0;
        return 0ULL;
    }
    uint64_t h = ng_fnv1a_init();
    uint8_t buf[4096];
    size_t n = 0;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        h = ng_fnv1a_bytes(h, buf, n);
    }
    fclose(fp);
    if (ok_out) *ok_out = 1;
    return h;
}
