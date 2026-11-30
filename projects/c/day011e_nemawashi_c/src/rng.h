#ifndef DAY011E_RNG_H
#define DAY011E_RNG_H

#include <stdint.h>
#include <stddef.h>

#define FNV_OFFSET_64 14695981039346656037ULL
#define FNV_PRIME_64  1099511628211ULL

typedef struct {
    uint64_t s[4];
} Xoshiro256;

uint64_t splitmix64_next(uint64_t *state);
void xoshiro256_seed(Xoshiro256 *rng, uint64_t seed);
uint64_t xoshiro256_next(Xoshiro256 *rng);
int32_t xoshiro_range_i32(Xoshiro256 *rng, int32_t lo, int32_t hi);
uint64_t derive_scenario_seed(uint64_t master, uint32_t sc_id);
uint64_t derive_entity_seed(uint64_t master, uint32_t ent_id);
uint64_t fnv1a_bytes(const void *data, size_t len, uint64_t h);
uint64_t fnv1a_cstr(const char *s, uint64_t h);

#endif
