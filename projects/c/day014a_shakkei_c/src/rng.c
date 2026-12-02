#include "rng.h"

#include <limits.h>
#include <string.h>

static uint64_t g_hot_loop_allocs = 0;

static uint64_t sh_rotl64(uint64_t x, int k) {
    return (x << k) | (x >> (64 - k));
}

uint64_t sh_splitmix64_next(uint64_t *state) {
    uint64_t z = (*state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

void sh_xoshiro256_init(ShRng *rng, uint64_t seed) {
    uint64_t sm = seed;
    rng->s[0] = sh_splitmix64_next(&sm);
    rng->s[1] = sh_splitmix64_next(&sm);
    rng->s[2] = sh_splitmix64_next(&sm);
    rng->s[3] = sh_splitmix64_next(&sm);
    if ((rng->s[0] | rng->s[1] | rng->s[2] | rng->s[3]) == 0ULL) {
        rng->s[0] = 0x9E3779B97F4A7C15ULL;
    }
}

uint64_t sh_xoshiro256_next(ShRng *rng) {
    const uint64_t result = sh_rotl64(rng->s[1] * 5ULL, 7) * 9ULL;
    const uint64_t t = rng->s[1] << 17;
    rng->s[2] ^= rng->s[0];
    rng->s[3] ^= rng->s[1];
    rng->s[1] ^= rng->s[2];
    rng->s[0] ^= rng->s[3];
    rng->s[2] ^= t;
    rng->s[3] = sh_rotl64(rng->s[3], 45);
    return result;
}

uint64_t sh_xoshiro256_range(ShRng *rng, uint64_t bound) {
    if (bound <= 1ULL) {
        return 0ULL;
    }
    uint64_t threshold = (0ULL - bound) % bound;
    for (;;) {
        uint64_t r = sh_xoshiro256_next(rng);
        if (r >= threshold) {
            return r % bound;
        }
    }
}

uint64_t sh_derive_scenario_seed(uint64_t master_seed, uint32_t scenario_id, uint32_t rep_id) {
    uint64_t x = master_seed ^ ((uint64_t)scenario_id * 0xD6E8FEB86659FD93ULL);
    x ^= ((uint64_t)rep_id * 0xA0761D6478BD642FULL);
    return sh_splitmix64_next(&x);
}

uint64_t sh_derive_entity_seed(uint64_t master_seed, uint32_t entity_id) {
    uint64_t x = master_seed ^ (((uint64_t)entity_id + 1ULL) * 0x9E3779B97F4A7C15ULL);
    return sh_splitmix64_next(&x);
}

uint64_t sh_pair_noise_u64(uint32_t src_id, uint32_t dst_id, uint32_t scenario_id, uint32_t rep_id) {
    uint64_t x = ((uint64_t)src_id << 32) | (uint64_t)dst_id;
    x ^= ((uint64_t)scenario_id + 1ULL) * 0xBF58476D1CE4E5B9ULL;
    x ^= ((uint64_t)rep_id + 1ULL) * 0x94D049BB133111EBULL;
    x ^= x >> 30;
    x *= 0xBF58476D1CE4E5B9ULL;
    x ^= x >> 27;
    x *= 0x94D049BB133111EBULL;
    return x ^ (x >> 31);
}

uint64_t sh_fnv1a_init(void) {
    return 14695981039346656037ULL;
}

uint64_t sh_fnv1a_bytes(uint64_t h, const void *data, size_t len) {
    const uint8_t *p = (const uint8_t *)data;
    for (size_t i = 0; i < len; ++i) {
        h ^= (uint64_t)p[i];
        h *= 1099511628211ULL;
    }
    return h;
}

uint64_t sh_fnv1a_u64(uint64_t h, uint64_t v) {
    return sh_fnv1a_bytes(h, &v, sizeof(v));
}

uint64_t sh_fnv1a_i64(uint64_t h, int64_t v) {
    return sh_fnv1a_bytes(h, &v, sizeof(v));
}

uint64_t sh_fnv1a_str(uint64_t h, const char *s) {
    if (!s) {
        return h;
    }
    return sh_fnv1a_bytes(h, s, strlen(s));
}

int sh_popcount64(uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(x);
#else
    x = x - ((x >> 1) & 0x5555555555555555ULL);
    x = (x & 0x3333333333333333ULL) + ((x >> 2) & 0x3333333333333333ULL);
    x = (x + (x >> 4)) & 0x0F0F0F0F0F0F0F0FULL;
    return (int)((x * 0x0101010101010101ULL) >> 56);
#endif
}

int64_t sh_add_i64(int64_t a, int64_t b, bool *overflow) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) {
        if (overflow) {
            *overflow = true;
        }
        return (b > 0) ? INT64_MAX : INT64_MIN;
    }
    return a + b;
}

int64_t sh_sub_i64(int64_t a, int64_t b, bool *overflow) {
    if ((b < 0 && a > INT64_MAX + b) || (b > 0 && a < INT64_MIN + b)) {
        if (overflow) {
            *overflow = true;
        }
        return (b < 0) ? INT64_MAX : INT64_MIN;
    }
    return a - b;
}

int64_t sh_mul_i64(int64_t a, int64_t b, bool *overflow) {
    if (a == 0 || b == 0) {
        return 0;
    }
    if (a == -1 && b == INT64_MIN) {
        if (overflow) {
            *overflow = true;
        }
        return INT64_MAX;
    }
    if (b == -1 && a == INT64_MIN) {
        if (overflow) {
            *overflow = true;
        }
        return INT64_MAX;
    }
    if (a > 0) {
        if (b > 0 && a > INT64_MAX / b) {
            if (overflow) *overflow = true;
            return INT64_MAX;
        }
        if (b < 0 && b < INT64_MIN / a) {
            if (overflow) *overflow = true;
            return INT64_MIN;
        }
    } else {
        if (b > 0 && a < INT64_MIN / b) {
            if (overflow) *overflow = true;
            return INT64_MIN;
        }
        if (b < 0 && a < INT64_MAX / b) {
            if (overflow) *overflow = true;
            return INT64_MAX;
        }
    }
    return a * b;
}

int64_t sh_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow) {
    if (denom == 0) {
        if (overflow) *overflow = true;
        return 0;
    }
    __int128 prod = (__int128)a * (__int128)b;
    __int128 q = prod / (__int128)denom;
    if (q > INT64_MAX) {
        if (overflow) *overflow = true;
        return INT64_MAX;
    }
    if (q < INT64_MIN) {
        if (overflow) *overflow = true;
        return INT64_MIN;
    }
    return (int64_t)q;
}

int64_t sh_clamp_i64(int64_t v, int64_t lo, int64_t hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void sh_hot_loop_alloc_reset(void) {
    g_hot_loop_allocs = 0;
}

void sh_hot_loop_alloc_mark(void) {
    g_hot_loop_allocs++;
}

uint64_t sh_hot_loop_alloc_count(void) {
    return g_hot_loop_allocs;
}
