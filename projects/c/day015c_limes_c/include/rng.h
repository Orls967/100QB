#ifndef LM_RNG_H
#define LM_RNG_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s[4];
} LmRng;

uint64_t lm_splitmix64_next(uint64_t *state);
void lm_xoshiro256_init(LmRng *rng, uint64_t seed);
uint64_t lm_xoshiro256_next(LmRng *rng);
uint64_t lm_xoshiro256_range(LmRng *rng, uint64_t bound);
uint64_t lm_derive_seed(uint64_t base, uint64_t a, uint64_t b);
uint64_t lm_fnv1a64(const void *data, size_t len);
uint64_t lm_fnv1a64_file(const char *path);

#endif
