#ifndef NG_SCENARIOS_H
#define NG_SCENARIOS_H

#include "model.h"
#include "nagare.h"
#include "pairs.h"
#include "registry.h"

typedef struct {
    int num_rows;
    NgScenarioRow *rows;
    uint64_t scenarios_hash;
    int ledger_failures;
    int nan_inf_failures;
    double eco_settled_sum[NG_NUM_ECOSYSTEMS];
    double eco_offered_sum[NG_NUM_ECOSYSTEMS];
    int64_t eco_count[NG_NUM_ECOSYSTEMS];
} NgScenarioBatch;

typedef struct {
    NgScenarioRow rep_a[NG_SENTINEL_N48];
    NgScenarioRow rep_b[NG_SENTINEL_N48];
} NgSentinelPair;

int ng_scenarios_run_batch(const NgConfig *cfg, const NgRegistry *reg, const NgPairTable *pt,
                           const NgModelTables *mt, int count, NgScenarioBatch *out);
void ng_scenarios_batch_free(NgScenarioBatch *batch);

NgScenarioRow ng_run_single_scenario_stochastic(const NgRegistry *reg, const NgPairTable *pt,
                                                const NgModelTables *mt, int32_t scenario_id,
                                                uint64_t rep_seed);

void ng_run_sentinel_pair(const NgRegistry *reg, const NgPairTable *pt, const NgModelTables *mt,
                          int32_t scen_a, int32_t scen_b, uint64_t base_seed, int n_reps,
                          NgSentinelPair *out);

int ng_scenarios_verify_batch_invariants(const NgScenarioBatch *batch);
uint64_t ng_scenarios_hash_prefix(const NgScenarioBatch *batch, int prefix_len);

#endif /* NG_SCENARIOS_H */
