#ifndef EP_RNG_H
#define EP_RNG_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s[4];
} EpRng;

uint64_t ep_splitmix64(uint64_t *state);
void ep_rng_seed(EpRng *rng, uint64_t seed);
uint64_t ep_rng_next(EpRng *rng);
uint64_t ep_derive_seed(uint64_t master, uint64_t a, uint64_t b);
uint64_t ep_fnv1a64(const void *data, size_t len);

#endif
