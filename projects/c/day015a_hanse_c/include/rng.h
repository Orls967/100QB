#ifndef HS_RNG_H
#define HS_RNG_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s[4];
} HsRng;

uint64_t hs_splitmix64_next(uint64_t *state);
void hs_xoshiro256_init(HsRng *rng, uint64_t seed);
uint64_t hs_xoshiro256_next(HsRng *rng);
uint64_t hs_xoshiro256_range(HsRng *rng, uint64_t bound);
uint64_t hs_derive_seed(uint64_t base, uint64_t a, uint64_t b);
uint64_t hs_fnv1a64(const void *data, size_t len);
uint64_t hs_fnv1a64_file(const char *path);

#endif
