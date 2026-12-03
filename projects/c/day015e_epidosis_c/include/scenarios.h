#ifndef EP_SCENARIOS_H
#define EP_SCENARIOS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    EpScenarioParams params;
} EpScenarioJob;

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t dec;
    uint8_t dem;
    uint8_t cap;
    uint8_t rule;
    uint8_t pol;
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_ledgers;
    uint32_t non_finite;
    uint32_t oob;
    int64_t offered;
    int64_t transferred_out;
    int64_t transferred_in;
    int64_t retained;
    int64_t rejected;
    int64_t lost;
    int64_t quarantined;
    double exchange_fulfillment_ratio;
    double viable_end_ratio;
    double dispatched_fail_ratio;
    double transit_loss_rate;
    double duplicate_coverage_idx;
    int32_t eco_fulfill_bp[EP_NUM_ECOSYSTEMS];
} EpScenarioResult;

void ep_build_factorial_jobs(EpScenarioJob *jobs, uint32_t count);
bool ep_run_factorial_workers(const EpRegistry *reg, const EpPairTable *pt,
                              const EpScenarioJob *jobs, uint32_t count,
                              int workers, uint64_t seed_offset,
                              EpScenarioResult *out);
uint64_t ep_hash_scenario_results(const EpScenarioResult *res, uint32_t count);
void ep_hot_loop_alloc_reset(void);
uint64_t ep_hot_loop_alloc_count(void);

#endif
