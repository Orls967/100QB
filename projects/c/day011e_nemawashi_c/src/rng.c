#include "rng.h"

uint64_t splitmix64_next(uint64_t *state) {
    uint64_t z = (*state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

static inline uint64_t rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

void xoshiro256_seed(Xoshiro256 *rng, uint64_t seed) {
    uint64_t sm = seed;
    rng->s[0] = splitmix64_next(&sm);
    rng->s[1] = splitmix64_next(&sm);
    rng->s[2] = splitmix64_next(&sm);
    rng->s[3] = splitmix64_next(&sm);
}

uint64_t xoshiro256_next(Xoshiro256 *rng) {
    uint64_t result = rotl64(rng->s[0] + rng->s[3], 23) + rng->s[0];
    uint64_t t = rng->s[1] << 17;
    rng->s[2] ^= rng->s[0];
    rng->s[3] ^= rng->s[1];
    rng->s[1] ^= rng->s[2];
    rng->s[0] ^= rng->s[3];
    rng->s[2] ^= t;
    rng->s[3] = rotl64(rng->s[3], 45);
    return result;
}

int32_t xoshiro_range_i32(Xoshiro256 *rng, int32_t lo, int32_t hi) {
    if (hi <= lo) {
        return lo;
    }
    uint64_t span = (uint64_t)(hi - lo + 1);
    return lo + (int32_t)(xoshiro256_next(rng) % span);
}

uint64_t derive_scenario_seed(uint64_t master, uint32_t sc_id) {
    uint64_t x = master ^ ((uint64_t)(sc_id + 1U) * 0xD6E8FEB86659FD93ULL);
    return splitmix64_next(&x);
}

uint64_t derive_entity_seed(uint64_t master, uint32_t ent_id) {
    uint64_t x = master ^ ((uint64_t)(ent_id + 101U) * 0xA5A3564E27F8862DULL);
    return splitmix64_next(&x);
}

uint64_t fnv1a_bytes(const void *data, size_t len, uint64_t h) {
    const uint8_t *p = (const uint8_t *)data;
    for (size_t i = 0; i < len; i++) {
        h ^= (uint64_t)p[i];
        h *= FNV_PRIME_64;
    }
    return h;
}

uint64_t fnv1a_cstr(const char *s, uint64_t h) {
    while (*s) {
        h ^= (uint64_t)(uint8_t)(*s++);
        h *= FNV_PRIME_64;
    }
    return h;
}
