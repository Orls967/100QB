#ifndef CURSUS_PAIRS_H
#define CURSUS_PAIRS_H

#include "registry.h"
#include <stdint.h>

#define CR_DIRECTED_PAIRS (CR_NUM_ENTITIES * (CR_NUM_ENTITIES - 1))
#define CR_BITMAP_WORDS   (((CR_NUM_ENTITIES * CR_NUM_ENTITIES) + 63) / 64)

typedef enum {
    CR_GATE_ROUTED = 0,
    CR_GATE_WRONG_STAGE = 1,
    CR_GATE_NO_ROUTE = 2,
    CR_GATE_CAP_FULL = 3,
    CR_GATE_MISSED_HANDOFF = 4,
    CR_GATE_COUNT = 5
} cr_pair_gate_t;

typedef struct {
    int32_t dist_su[CR_NUM_CLUSTERS][CR_NUM_CLUSTERS];
    uint8_t adj[CR_NUM_HUBS][CR_NUM_HUBS];
    int32_t leg_cap[CR_NUM_HUBS][CR_NUM_HUBS];
} cr_graph_t;

typedef struct {
    uint64_t expected_pairs;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    uint64_t gate_counts[CR_GATE_COUNT];
    uint64_t pair_fnv1a;
} cr_pairs_result_t;

typedef struct {
    uint64_t bitmap[CR_BITMAP_WORDS];
} cr_pair_scratch_t;

void cr_graph_init(cr_graph_t *g);
int cr_verify_graph_invariants(const cr_graph_t *g);
const char *cr_gate_name(cr_pair_gate_t gate);
void cr_eval_all_pairs(const cr_registry_t *reg,
                       const cr_graph_t *g,
                       cr_pair_scratch_t *scratch,
                       int32_t relay_period_q10,
                       int32_t cap_mult_q10,
                       int32_t dis_profile,
                       int32_t rule_id,
                       int32_t pol_id,
                       int32_t hole_u,
                       int32_t hole_v,
                       int32_t sens_hub_edge,
                       cr_pairs_result_t *out);

#endif
