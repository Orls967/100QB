#ifndef LM_SCENARIOS_H
#define LM_SCENARIOS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    LmScenarioParams params;
} LmScenarioJob;

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t fuel;
    uint8_t cost;
    uint8_t cap;
    uint8_t prio;
    uint8_t pol;
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_ledgers;
    uint32_t non_finite;
    uint32_t oob;
    int64_t offered;
    int64_t deployed;
    int64_t lent;
    int64_t rejected;
    int64_t lost;
    int64_t stored;
    double deployed_ratio;
    double burn_area_ratio;
    double response_min;
    double fatigue_loss_rate;
    double deploy_cost_idx;
    int32_t eco_deployed_bp[LM_NUM_ECOSYSTEMS];
} LmScenarioResult;

void lm_build_factorial_jobs(LmScenarioJob *jobs, uint32_t count);
bool lm_run_factorial_workers(const LmRegistry *reg, const LmPairTable *pt,
                              const LmScenarioJob *jobs, uint32_t count,
                              int workers, uint64_t seed_offset,
                              LmScenarioResult *out);
uint64_t lm_hash_scenario_results(const LmScenarioResult *res, uint32_t count);
void lm_hot_loop_alloc_reset(void);
uint64_t lm_hot_loop_alloc_count(void);

#endif
