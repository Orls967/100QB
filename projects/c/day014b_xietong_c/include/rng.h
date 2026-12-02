#ifndef XIETONG_RNG_H
#define XIETONG_RNG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define XT_MASTER_SEED 0x584945544F4E4714ULL
#define XT_SPEC_LOCK_HASH "247571396f664afd"

typedef struct {
    uint64_t s[4];
} XtRng;

uint64_t xt_splitmix64_next(uint64_t *state);
void xt_xoshiro256_init(XtRng *rng, uint64_t seed);
uint64_t xt_xoshiro256_next(XtRng *rng);
uint64_t xt_xoshiro256_range(XtRng *rng, uint64_t bound);

uint64_t xt_derive_scenario_seed(uint64_t master_seed, uint32_t scenario_id, uint32_t rep_id);
uint64_t xt_derive_entity_seed(uint64_t master_seed, uint32_t entity_id);
uint64_t xt_pair_noise_u64(uint32_t src_id, uint32_t dst_id, uint32_t scenario_id, uint32_t rep_id);

uint64_t xt_fnv1a_init(void);
uint64_t xt_fnv1a_bytes(uint64_t h, const void *data, size_t len);
uint64_t xt_fnv1a_u64(uint64_t h, uint64_t v);
uint64_t xt_fnv1a_i64(uint64_t h, int64_t v);

int xt_popcount64(uint64_t x);

int64_t xt_add_i64(int64_t a, int64_t b, bool *overflow);
int64_t xt_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow);
int64_t xt_clamp_i64(int64_t v, int64_t lo, int64_t hi);

void xt_hot_loop_alloc_reset(void);
void xt_hot_loop_alloc_mark(void);
uint64_t xt_hot_loop_alloc_count(void);

#endif
