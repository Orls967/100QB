#ifndef PH_RNG_H
#define PH_RNG_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s[4];
} PhXoshiro256;

uint64_t ph_splitmix64(uint64_t *state);
uint64_t ph_mix64(uint64_t x);
void ph_rng_seed(PhXoshiro256 *rng, uint64_t seed);
uint64_t ph_rng_next(PhXoshiro256 *rng);
double ph_rng_uniform01(PhXoshiro256 *rng);
double ph_rng_normal_approx(PhXoshiro256 *rng);

uint64_t ph_fnv1a64_bytes(const void *data, size_t len, uint64_t init);
uint64_t ph_fnv1a64_str(const char *s, uint64_t init);
uint64_t ph_hash_file_fnv1a(const char *path, int *ok_out);

#endif /* PH_RNG_H */
