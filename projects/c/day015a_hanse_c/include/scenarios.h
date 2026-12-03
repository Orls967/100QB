#ifndef HS_SCENARIOS_H
#define HS_SCENARIOS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    HsScenarioParams params;
} HsScenarioJob;

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t tide;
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
    int64_t used;
    int64_t diverted;
    int64_t rejected;
    int64_t lost;
    int64_t queued;
    double used_ratio;
    double wait_mean;
    double bunch_ratio;
    double peak_queue;
    double demurrage_cost;
    int32_t eco_used_bp[HS_NUM_ECOSYSTEMS];
} HsScenarioResult;

void hs_build_factorial_jobs(HsScenarioJob *jobs, uint32_t count);
bool hs_run_factorial_workers(const HsRegistry *reg, const HsPairTable *pt,
                              const HsScenarioJob *jobs, uint32_t count,
                              int workers, uint64_t seed_offset,
                              HsScenarioResult *out);
uint64_t hs_hash_scenario_results(const HsScenarioResult *res, uint32_t count);
void hs_hot_loop_alloc_reset(void);
uint64_t hs_hot_loop_alloc_count(void);

#endif
