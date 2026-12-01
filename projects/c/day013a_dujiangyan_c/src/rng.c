#include "rng.h"

#include <limits.h>

static inline uint64_t rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t dj_splitmix64_next(uint64_t *state) {
    uint64_t z = (*state += 0x9e3779b97f4a7c15ULL);
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

void dj_xoshiro256_init(DjXoshiro256 *rng, uint64_t seed) {
    uint64_t sm = seed;
    rng->s[0] = dj_splitmix64_next(&sm);
    rng->s[1] = dj_splitmix64_next(&sm);
    rng->s[2] = dj_splitmix64_next(&sm);
    rng->s[3] = dj_splitmix64_next(&sm);
    if ((rng->s[0] | rng->s[1] | rng->s[2] | rng->s[3]) == 0ULL) {
        rng->s[0] = 0x9e3779b97f4a7c15ULL;
    }
}

uint64_t dj_xoshiro256_next(DjXoshiro256 *rng) {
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

uint64_t dj_derive_scenario_seed(uint32_t sc_id, uint32_t dis, uint32_t qual,
                                 uint32_t tar, uint32_t cap, uint32_t con,
                                 uint32_t pol) {
    uint64_t h = 0x517cc1b727220a95ULL;
    h ^= (uint64_t)sc_id * 0x9e3779b97f4a7c15ULL;
    h = dj_splitmix64_next(&h);
    h ^= ((uint64_t)dis << 40) | ((uint64_t)qual << 32) | ((uint64_t)tar << 24) |
         ((uint64_t)cap << 16) | ((uint64_t)con << 8) | (uint64_t)pol;
    return dj_splitmix64_next(&h);
}

uint64_t dj_derive_entity_seed(uint32_t entity_id, uint32_t eco_id, uint32_t role_id) {
    uint64_t h = 0xa0761d6478bd642fULL;
    h ^= ((uint64_t)entity_id << 32) | ((uint64_t)eco_id << 16) | (uint64_t)role_id;
    return dj_splitmix64_next(&h);
}

uint64_t dj_fnv1a_init(void) {
    return 14695981039346656037ULL;
}

uint64_t dj_fnv1a_update(uint64_t h, const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    for (size_t i = 0; i < len; ++i) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t dj_fnv1a_bytes(const void *data, size_t len) {
    return dj_fnv1a_update(dj_fnv1a_init(), data, len);
}

uint64_t dj_fnv1a_u64(uint64_t h, uint64_t val) {
    uint8_t buf[8];
    for (int i = 0; i < 8; ++i) {
        buf[i] = (uint8_t)((val >> (i * 8)) & 0xffU);
    }
    return dj_fnv1a_update(h, buf, 8);
}

uint32_t dj_popcount64(uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return (uint32_t)__builtin_popcountll(x);
#else
    x = x - ((x >> 1) & 0x5555555555555555ULL);
    x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
    x = (x + (x >> 4)) & 0x0f0f0f0f0f0f0f0fULL;
    return (uint32_t)((x * 0x0101010101010101ULL) >> 56);
#endif
}

bool dj_add_i64(int64_t a, int64_t b, int64_t *out) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) {
        return false;
    }
    *out = a + b;
    return true;
}

bool dj_mul_i64(int64_t a, int64_t b, int64_t *out) {
    if (a == 0 || b == 0) {
        *out = 0;
        return true;
    }
    if (a > 0) {
        if (b > 0) {
            if (a > INT64_MAX / b) return false;
        } else {
            if (b < INT64_MIN / a) return false;
        }
    } else {
        if (b > 0) {
            if (a < INT64_MIN / b) return false;
        } else {
            if (a != 0 && b < INT64_MAX / a) return false;
        }
    }
    *out = a * b;
    return true;
}

int64_t dj_clamp_i64(int64_t x, int64_t lo, int64_t hi) {
    if (x < lo) return lo;
    if (x > hi) return hi;
    return x;
}

int64_t dj_mul_div_i64(int64_t a, int64_t b, int64_t denom) {
    if (denom == 0) return 0;
    int64_t prod = 0;
    if (dj_mul_i64(a, b, &prod)) {
        return prod / denom;
    }
    /* Safe 128-bit-free fallback for large operands using quotient/remainder */
    int64_t q = a / denom;
    int64_t r = a % denom;
    return q * b + (r * b) / denom;
}
