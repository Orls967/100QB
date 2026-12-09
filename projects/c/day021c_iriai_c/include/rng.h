#ifndef IRIAI_RNG_H
#define IRIAI_RNG_H

#include <stddef.h>
#include <stdint.h>

#define IRIAI_FNV1A_OFFSET 14695981039346656037ULL
#define IRIAI_FNV1A_PRIME 1099511628211ULL

typedef struct {
    uint64_t state;
} IriaiFNV1a;

typedef struct {
    uint64_t s[4];
} IriaiXoshiro;

void iriai_fnv_init(IriaiFNV1a* h);
void iriai_fnv_bytes(IriaiFNV1a* h, const char* data, size_t len);
void iriai_fnv_cstr(IriaiFNV1a* h, const char* s);
void iriai_fnv_hex(const IriaiFNV1a* h, char out[17]);
uint64_t iriai_fnv_hash_bytes(const char* data, size_t len);

uint64_t iriai_splitmix64_step(uint64_t* state);
void iriai_rng_seed(IriaiXoshiro* g, uint64_t seed);
uint64_t iriai_rng_u64(IriaiXoshiro* g);
double iriai_rng_double(IriaiXoshiro* g);
double iriai_rng_normal(IriaiXoshiro* g);
int iriai_rng_poisson(IriaiXoshiro* g, double lambda);
double iriai_rng_gamma(IriaiXoshiro* g, double shape, double scale);
double iriai_rng_beta(IriaiXoshiro* g, double alpha, double beta_p);
double iriai_rng_weibull(IriaiXoshiro* g, double shape, double scale);

size_t iriai_fmt_i64(char* dst, int64_t v);
size_t iriai_fmt_fixed(char* dst, double v, int decimals);

#endif
