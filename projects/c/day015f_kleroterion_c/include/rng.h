#ifndef KL_RNG_H
#define KL_RNG_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint64_t s[4];
} kl_rng_t;

uint64_t kl_splitmix64(uint64_t *state);
void kl_rng_seed(kl_rng_t *rng, uint64_t seed);
uint64_t kl_rng_next(kl_rng_t *rng);
double kl_rng_uniform01(kl_rng_t *rng);
double kl_rng_normal01(kl_rng_t *rng);
double kl_rng_gamma(kl_rng_t *rng, double alpha);
double kl_rng_beta(kl_rng_t *rng, double alpha, double beta);
double kl_rng_lognormal(kl_rng_t *rng, double mu_log, double sigma_log);
double kl_rng_weibull(kl_rng_t *rng, double k, double lambda);
uint64_t kl_derive_seed(uint64_t base, uint64_t a, uint64_t b, uint64_t c);
uint64_t kl_fnv1a64(const void *data, size_t len, uint64_t basis);

#endif
