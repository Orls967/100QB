#ifndef SY_RNG_H
#define SY_RNG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s[4];
} SyXoshiro256;

uint64_t sy_splitmix64_next(uint64_t *state);
void sy_xoshiro256_init(SyXoshiro256 *rng, uint64_t seed);
uint64_t sy_xoshiro256_next(SyXoshiro256 *rng);

uint64_t sy_derive_scenario_seed(uint32_t sc_id, uint32_t dis, uint32_t qual,
                                 uint32_t prc, uint32_t cap, uint32_t con,
                                 uint32_t pol);
uint64_t sy_derive_entity_seed(uint32_t entity_id, uint32_t eco_id, uint32_t role_id);

uint64_t sy_fnv1a_init(void);
uint64_t sy_fnv1a_update(uint64_t h, const void *data, size_t len);
uint64_t sy_fnv1a_bytes(const void *data, size_t len);
uint64_t sy_fnv1a_u64(uint64_t h, uint64_t val);

uint32_t sy_popcount64(uint64_t x);

bool sy_add_i64(int64_t a, int64_t b, int64_t *out);
bool sy_mul_i64(int64_t a, int64_t b, int64_t *out);
int64_t sy_clamp_i64(int64_t x, int64_t lo, int64_t hi);
int64_t sy_mul_div_i64(int64_t a, int64_t b, int64_t denom);

#endif /* SY_RNG_H */
