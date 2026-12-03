#include "rng.h"

#include <stdio.h>

static inline uint64_t bc_rotl(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t bc_splitmix64_next(uint64_t *state) {
    uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void bc_xoshiro256_init(BcRng *rng, uint64_t seed) {
    uint64_t sm = seed;
    rng->s[0] = bc_splitmix64_next(&sm);
    rng->s[1] = bc_splitmix64_next(&sm);
    rng->s[2] = bc_splitmix64_next(&sm);
    rng->s[3] = bc_splitmix64_next(&sm);
    if ((rng->s[0] | rng->s[1] | rng->s[2] | rng->s[3]) == 0ULL) {
        rng->s[0] = 0x123456789abcdef0ULL;
    }
}

uint64_t bc_xoshiro256_next(BcRng *rng) {
    uint64_t *s = rng->s;
    uint64_t result = bc_rotl(s[0] + s[3], 23) + s[0];
    uint64_t t = s[1] << 17;
    s[2] ^= s[0];
    s[3] ^= s[1];
    s[1] ^= s[2];
    s[0] ^= s[3];
    s[2] ^= t;
    s[3] = bc_rotl(s[3], 45);
    return result;
}

uint64_t bc_xoshiro256_range(BcRng *rng, uint64_t bound) {
    if (bound <= 1ULL) return 0ULL;
    uint64_t threshold = (0ULL - bound) % bound;
    for (;;) {
        uint64_t r = bc_xoshiro256_next(rng);
        if (r >= threshold) return r % bound;
    }
}

uint64_t bc_derive_seed(uint64_t base, uint64_t a, uint64_t b) {
    uint64_t x = base ^ (a * 0x9e3779b97f4a7c15ULL);
    x ^= bc_rotl(b * 0xbf58476d1ce4e5b9ULL, 19);
    return bc_splitmix64_next(&x);
}

uint64_t bc_fnv1a64(const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < len; ++i) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t bc_fnv1a64_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0ULL;
    uint64_t h = 14695981039346656037ULL;
    uint8_t buf[4096];
    size_t n = 0;
    while ((n = fread(buf, 1, sizeof(buf), fp)) > 0) {
        for (size_t i = 0; i < n; ++i) {
            h ^= (uint64_t)buf[i];
            h *= 1099511628211ULL;
        }
    }
    fclose(fp);
    return h;
}
