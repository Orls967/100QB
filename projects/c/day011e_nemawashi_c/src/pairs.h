#ifndef DAY011E_PAIRS_H
#define DAY011E_PAIRS_H

#include "config.h"
#include "registry.h"
#include <stdint.h>

typedef struct {
    int16_t *pair_from;
    int16_t *pair_to;
    int16_t *pair_step;
    int16_t *eco_from;
    int16_t *eco_to;
    uint8_t *same_eco;
    int32_t *compat_bp;
    int32_t *base_offer;
    int32_t *base_noise_ppm;
    int32_t *tol_ppm;
    int32_t *yield_bp;
    int32_t *degrade_bp;
    int32_t *cap_units;
    int32_t *direct_align_bp;
    int32_t *trans_cost;
    int32_t *sec_impact_per_k;
    int32_t *pair_jitter_bp;
} AllPairsTables;

typedef struct {
    uint32_t sc_id;
    int dis_id;
    int qual_id;
    int cost_id;
    int cap_id;
    int cont_id;
    int pol_id;
    int32_t expected_pairs;
    int32_t observed_pairs;
    int32_t missing_pairs;
    int32_t self_pairs;
    int64_t flow_in;
    int64_t aligned_reused;
    int64_t recovered;
    int64_t rejected;
    int64_t rule_lost;
    int64_t stored;
    int64_t balance_residual;
    double align_ratio;
    double reject_ratio;
    double quality_loss_ratio;
    double total_cost_k;
    double cap_util_ratio;
    double synth_impact;
    double avg_consensus_steps;
    double equity_gini;
    int32_t accepted_pairs;
    int32_t rejected_pairs;
    int32_t stored_pairs;
    int64_t eco_in[NUM_ECOSYSTEMS];
    int64_t eco_reused[NUM_ECOSYSTEMS];
    int64_t eco_recovered[NUM_ECOSYSTEMS];
    int64_t eco_rejected[NUM_ECOSYSTEMS];
    int64_t eco_lost[NUM_ECOSYSTEMS];
    int64_t eco_stored[NUM_ECOSYSTEMS];
    int64_t eco_noise_sum[NUM_ECOSYSTEMS];
    int64_t eco_cross_cnt[NUM_ECOSYSTEMS];
} ScenarioResult;

typedef struct {
    int32_t expected_pairs;
    int32_t observed_pairs;
    int32_t missing_pairs;
    int32_t self_pairs;
} BitmapAudit;

AllPairsTables *alloc_all_pairs_tables(const EntitySpec ents[NUM_ENTITIES], const int32_t role_compat[NUM_ROLES][NUM_ROLES]);
void free_all_pairs_tables(AllPairsTables *t);
BitmapAudit audit_pairs_bitmap(const AllPairsTables *t);
ScenarioResult evaluate_scenario_pairs(
    const AllPairsTables *t,
    uint32_t sc_id,
    int dis_id,
    int qual_id,
    int cost_id,
    int cap_id,
    int cont_id,
    int pol_id
);

#endif
