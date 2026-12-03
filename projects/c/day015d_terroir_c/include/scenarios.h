#ifndef TR_SCENARIOS_H
#define TR_SCENARIOS_H

#include "pairs.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    TrScenarioParams params;
} TrScenarioJob;

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t rev;
    uint8_t price_reg;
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
    int64_t issued;
    int64_t buffered;
    int64_t rejected;
    int64_t reversed;
    int64_t stored;
    double issued_ratio;
    double uncovered_reversal_ratio;
    double problematic_issued_ratio;
    double illegal_logging_rate;
    double carbon_price_idx;
    int32_t eco_issued_bp[TR_NUM_ECOSYSTEMS];
} TrScenarioResult;

void tr_build_factorial_jobs(TrScenarioJob *jobs, uint32_t count);
bool tr_run_factorial_workers(const TrRegistry *reg, const TrPairTable *pt,
                              const TrScenarioJob *jobs, uint32_t count,
                              int workers, uint64_t seed_offset,
                              TrScenarioResult *out);
uint64_t tr_hash_scenario_results(const TrScenarioResult *res, uint32_t count);
void tr_hot_loop_alloc_reset(void);
uint64_t tr_hot_loop_alloc_count(void);

#endif
