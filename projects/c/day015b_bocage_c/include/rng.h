#ifndef BC_RNG_H
#define BC_RNG_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s[4];
} BcRng;

uint64_t bc_splitmix64_next(uint64_t *state);
void bc_xoshiro256_init(BcRng *rng, uint64_t seed);
uint64_t bc_xoshiro256_next(BcRng *rng);
uint64_t bc_xoshiro256_range(BcRng *rng, uint64_t bound);
uint64_t bc_derive_seed(uint64_t base, uint64_t a, uint64_t b);
uint64_t bc_fnv1a64(const void *data, size_t len);
uint64_t bc_fnv1a64_file(const char *path);

#endif
