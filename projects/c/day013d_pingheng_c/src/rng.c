#include "rng.h"

#include <math.h>
#include <stdio.h>

static inline uint64_t rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t ph_splitmix64(uint64_t *state) {
    uint64_t z = (*state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

uint64_t ph_mix64(uint64_t x) {
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

void ph_rng_seed(PhXoshiro256 *rng, uint64_t seed) {
    uint64_t sm = seed;
    rng->s[0] = ph_splitmix64(&sm);
    rng->s[1] = ph_splitmix64(&sm);
    rng->s[2] = ph_splitmix64(&sm);
    rng->s[3] = ph_splitmix64(&sm);
    if ((rng->s[0] | rng->s[1] | rng->s[2] | rng->s[3]) == 0ULL) {
        rng->s[0] = 0x123456789ABCDEF0ULL;
    }
}

uint64_t ph_rng_next(PhXoshiro256 *rng) {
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

double ph_rng_uniform01(PhXoshiro256 *rng) {
    return (double)(ph_rng_next(rng) >> 11) * 0x1.0p-53;
}

double ph_rng_normal_approx(PhXoshiro256 *rng) {
    double sum = 0.0;
    for (int i = 0; i < 6; ++i) {
        sum += ph_rng_uniform01(rng);
    }
    return (sum - 3.0) * 1.4142135623730951;
}

uint64_t ph_fnv1a64_bytes(const void *data, size_t len, uint64_t init) {
    const uint8_t *p = (const uint8_t *)data;
    uint64_t h = init ? init : 14695981039346656037ULL;
    for (size_t i = 0; i < len; ++i) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t ph_fnv1a64_str(const char *s, uint64_t init) {
    uint64_t h = init ? init : 14695981039346656037ULL;
    while (*s) {
        h ^= (uint8_t)(*s++);
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t ph_hash_file_fnv1a(const char *path, int *ok_out) {
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        if (ok_out) *ok_out = 0;
        return 0ULL;
    }
    uint8_t buf[8192];
    uint64_t h = 14695981039346656037ULL;
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        h = ph_fnv1a64_bytes(buf, n, h);
    }
    fclose(fp);
    if (ok_out) *ok_out = 1;
    return h;
}
