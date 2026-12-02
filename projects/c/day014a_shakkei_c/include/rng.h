#ifndef SHAKKEI_RNG_H
#define SHAKKEI_RNG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SH_MASTER_SEED 0x5348414B4B454914ULL
#define SH_SPEC_LOCK_HASH "6c5c902a39a74c89"

typedef struct {
    uint64_t s[4];
} ShRng;

uint64_t sh_splitmix64_next(uint64_t *state);
void sh_xoshiro256_init(ShRng *rng, uint64_t seed);
uint64_t sh_xoshiro256_next(ShRng *rng);
uint64_t sh_xoshiro256_range(ShRng *rng, uint64_t bound);

uint64_t sh_derive_scenario_seed(uint64_t master_seed, uint32_t scenario_id, uint32_t rep_id);
uint64_t sh_derive_entity_seed(uint64_t master_seed, uint32_t entity_id);
uint64_t sh_pair_noise_u64(uint32_t src_id, uint32_t dst_id, uint32_t scenario_id, uint32_t rep_id);

uint64_t sh_fnv1a_init(void);
uint64_t sh_fnv1a_bytes(uint64_t h, const void *data, size_t len);
uint64_t sh_fnv1a_u64(uint64_t h, uint64_t v);
uint64_t sh_fnv1a_i64(uint64_t h, int64_t v);
uint64_t sh_fnv1a_str(uint64_t h, const char *s);

int sh_popcount64(uint64_t x);

int64_t sh_add_i64(int64_t a, int64_t b, bool *overflow);
int64_t sh_sub_i64(int64_t a, int64_t b, bool *overflow);
int64_t sh_mul_i64(int64_t a, int64_t b, bool *overflow);
int64_t sh_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow);
int64_t sh_clamp_i64(int64_t v, int64_t lo, int64_t hi);

void sh_hot_loop_alloc_reset(void);
void sh_hot_loop_alloc_mark(void);
uint64_t sh_hot_loop_alloc_count(void);

#endif
