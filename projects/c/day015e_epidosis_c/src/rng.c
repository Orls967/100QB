#include "rng.h"

/* SplitMix64 seeder for xoshiro256++ (C-05). */
uint64_t ep_splitmix64(uint64_t *state) {
    uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void ep_rng_seed(EpRng *rng, uint64_t seed) {
    uint64_t st = seed;
    rng->s[0] = ep_splitmix64(&st);
    rng->s[1] = ep_splitmix64(&st);
    rng->s[2] = ep_splitmix64(&st);
    rng->s[3] = ep_splitmix64(&st);
}

static inline uint64_t ep_rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

/* xoshiro256++ core generator. */
uint64_t ep_rng_next(EpRng *rng) {
    const uint64_t result = ep_rotl64(rng->s[0] + rng->s[3], 23) + rng->s[0];
    const uint64_t t = rng->s[1] << 17;

    rng->s[2] ^= rng->s[0];
    rng->s[3] ^= rng->s[1];
    rng->s[1] ^= rng->s[2];
    rng->s[0] ^= rng->s[3];
    rng->s[2] ^= t;
    rng->s[3] = ep_rotl64(rng->s[3], 45);
    return result;
}

uint64_t ep_derive_seed(uint64_t master, uint64_t a, uint64_t b) {
    uint64_t st = master ^ (a * 0x9e3779b97f4a7c15ULL) ^ (b * 0xbf58476d1ce4e5b9ULL);
    return ep_splitmix64(&st);
}

uint64_t ep_fnv1a64(const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    uint64_t h = 14695981039346656037ULL;
    for (size_t i = 0; i < len; ++i) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}
