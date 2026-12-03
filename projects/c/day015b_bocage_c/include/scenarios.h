#ifndef BC_SCENARIOS_H
#define BC_SCENARIOS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    BcScenarioParams params;
} BcScenarioJob;

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t phen;
    uint8_t cost;
    uint8_t cap;
    uint8_t route;
    uint8_t pol;
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_ledgers;
    uint32_t non_finite;
    uint32_t oob;
    int64_t offered;
    int64_t served;
    int64_t relocated;
    int64_t rejected;
    int64_t lost;
    int64_t stored;
    double served_ratio;
    double nectar_gap_mean;
    double mortality_rate;
    double excess_density_ratio;
    double lease_cost_idx;
    int32_t eco_served_bp[BC_NUM_ECOSYSTEMS];
} BcScenarioResult;

void bc_build_factorial_jobs(BcScenarioJob *jobs, uint32_t count);
bool bc_run_factorial_workers(const BcRegistry *reg, const BcPairTable *pt,
                              const BcScenarioJob *jobs, uint32_t count,
                              int workers, uint64_t seed_offset,
                              BcScenarioResult *out);
uint64_t bc_hash_scenario_results(const BcScenarioResult *res, uint32_t count);
void bc_hot_loop_alloc_reset(void);
uint64_t bc_hot_loop_alloc_count(void);

#endif
