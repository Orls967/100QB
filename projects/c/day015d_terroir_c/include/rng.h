#ifndef TR_RNG_H
#define TR_RNG_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s[4];
} TrRng;

uint64_t tr_splitmix64(uint64_t *state);
void tr_rng_seed(TrRng *rng, uint64_t seed);
uint64_t tr_rng_next(TrRng *rng);
uint64_t tr_derive_seed(uint64_t master, uint64_t a, uint64_t b);
uint64_t tr_fnv1a64(const void *data, size_t len);

#endif
