#ifndef CURSUS_RNG_H
#define CURSUS_RNG_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    uint64_t s[4];
} cr_rng_t;

uint64_t cr_splitmix64(uint64_t *state);
void cr_rng_seed(cr_rng_t *rng, uint64_t seed);
uint64_t cr_rng_next(cr_rng_t *rng);
double cr_rng_u01(cr_rng_t *rng);
double cr_rng_normal(cr_rng_t *rng);
int32_t cr_rng_poisson(cr_rng_t *rng, double lambda);
double cr_rng_lognormal(cr_rng_t *rng, double mu_log, double sigma_log);
double cr_rng_beta(cr_rng_t *rng, double alpha, double beta);
int32_t cr_rng_discrete(cr_rng_t *rng, const double *probs, int32_t n);

uint64_t cr_fnv1a_bytes(const void *data, size_t len, uint64_t init);
uint64_t cr_fnv1a_file(const char *path);

#endif
