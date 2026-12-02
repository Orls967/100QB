#ifndef GONGSHENG_RNG_H
#define GONGSHENG_RNG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define GS_MASTER_SEED 0x474F4E4753481403ULL
#define GS_SPEC_LOCK_HASH "9f89aba87bb6a9a5"

typedef struct {
    uint64_t s[4];
} GsRng;

uint64_t gs_splitmix64_next(uint64_t *state);
void gs_xoshiro256_init(GsRng *rng, uint64_t seed);
uint64_t gs_xoshiro256_next(GsRng *rng);
uint64_t gs_xoshiro256_range(GsRng *rng, uint64_t bound);

uint64_t gs_derive_scenario_seed(uint64_t master_seed, uint32_t scenario_id, uint32_t rep_id);
uint64_t gs_derive_entity_seed(uint64_t master_seed, uint32_t entity_id);
uint64_t gs_pair_noise_u64(uint32_t src_id, uint32_t dst_id, uint32_t scenario_id, uint32_t rep_id);

uint64_t gs_fnv1a_init(void);
uint64_t gs_fnv1a_bytes(uint64_t h, const void *data, size_t len);
uint64_t gs_fnv1a_u64(uint64_t h, uint64_t v);
uint64_t gs_fnv1a_i64(uint64_t h, int64_t v);

int gs_popcount64(uint64_t x);

int64_t gs_add_i64(int64_t a, int64_t b, bool *overflow);
int64_t gs_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow);
int64_t gs_clamp_i64(int64_t v, int64_t lo, int64_t hi);

void gs_hot_loop_alloc_reset(void);
void gs_hot_loop_alloc_mark(void);
uint64_t gs_hot_loop_alloc_count(void);

#endif
