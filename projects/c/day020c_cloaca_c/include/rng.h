#ifndef CLOACA_RNG_H
#define CLOACA_RNG_H

#include <stddef.h>
#include <stdint.h>

#define CL_FNV1A_OFFSET_BASIS UINT64_C(14695981039346656037)
#define CL_FNV1A_PRIME UINT64_C(1099511628211)

typedef struct {
    uint64_t state;
} cl_fnv1a_t;

void cl_fnv1a_init(cl_fnv1a_t *h);
void cl_fnv1a_write_bytes(cl_fnv1a_t *h, const char *data, size_t len);
void cl_fnv1a_write_str(cl_fnv1a_t *h, const char *s);
void cl_fnv1a_hex(const cl_fnv1a_t *h, char out[17]);
uint64_t cl_hash_bytes(const char *data, size_t len);

uint64_t cl_splitmix64_step(uint64_t *state);
uint64_t cl_splitmix64_hash(uint64_t x);
double cl_pair_noise(uint64_t i, uint64_t j, uint64_t scenario);

typedef struct {
    uint64_t s[4];
} cl_xoshiro256pp_t;

void cl_rng_seed(cl_xoshiro256pp_t *g, uint64_t seed);
uint64_t cl_rng_u64(cl_xoshiro256pp_t *g);
double cl_rng_double(cl_xoshiro256pp_t *g);
double cl_rng_normal(cl_xoshiro256pp_t *g);
int cl_rng_poisson(cl_xoshiro256pp_t *g, double lambda);
double cl_rng_gamma(cl_xoshiro256pp_t *g, double shape, double scale);
double cl_rng_beta(cl_xoshiro256pp_t *g, double alpha, double beta_p);
double cl_rng_weibull(cl_xoshiro256pp_t *g, double shape, double scale);
double cl_rng_lognormal(cl_xoshiro256pp_t *g, double mu, double sigma);
int cl_rng_categorical(cl_xoshiro256pp_t *g, const double *weights, int count);

#endif
