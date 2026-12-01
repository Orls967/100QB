#ifndef NG_RNG_H
#define NG_RNG_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s[4];
} NgXoshiro256;

uint64_t ng_splitmix64(uint64_t *state);
void ng_rng_seed(NgXoshiro256 *rng, uint64_t seed);
uint64_t ng_rng_next(NgXoshiro256 *rng);
double ng_rng_uniform(NgXoshiro256 *rng);
double ng_rng_signed_unit(NgXoshiro256 *rng);
double ng_rng_normal(NgXoshiro256 *rng);

uint64_t ng_fnv1a_init(void);
uint64_t ng_fnv1a_bytes(uint64_t h, const void *data, size_t len);
uint64_t ng_fnv1a_u64(uint64_t h, uint64_t v);
uint64_t ng_fnv1a_f64(uint64_t h, double v);
uint64_t ng_hash_file_fnv1a(const char *path, int *ok_out);

#endif /* NG_RNG_H */
