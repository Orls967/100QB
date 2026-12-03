#ifndef KL_PAIRS_H
#define KL_PAIRS_H

#include "model.h"
#include "registry.h"
#include <stdint.h>

#define KL_BITMAP_WORDS (((KL_NUM_ENTITIES * KL_NUM_ENTITIES) + 63) / 64)
#define KL_EXPECTED_PAIRS ((uint64_t)KL_NUM_ENTITIES * (uint64_t)(KL_NUM_ENTITIES - 1))

typedef struct {
    uint64_t words[KL_BITMAP_WORDS];
} kl_pair_bitmap_t;

typedef struct {
    int step;
    int src_id;
    int rcv_id;
    double match_score;
    double wait_hr;
    double transit_hr;
    double ischemia_limit_hr;
    double dist_su;
    kl_gate_reason_t reason;
} kl_trace_entry_t;

void kl_bitmap_clear(kl_pair_bitmap_t *bm);
void kl_bitmap_set(kl_pair_bitmap_t *bm, int i, int j);
int kl_bitmap_get(const kl_pair_bitmap_t *bm, int i, int j);
void kl_bitmap_count(const kl_pair_bitmap_t *bm, uint64_t *observed,
                     uint64_t *missing, uint64_t *self_cnt);
void kl_run_all_pairs_audit(const kl_registry_t *reg, const kl_scenario_cfg_t *cfg,
                            kl_pair_bitmap_t *bm, kl_scenario_res_t *res,
                            kl_trace_entry_t *trace_buf, int trace_cap, int *trace_len);
int kl_test_hole_negative_control(const kl_registry_t *reg);
int kl_test_pair_sensitivity(const kl_registry_t *reg);

#endif
