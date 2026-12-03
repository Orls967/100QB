#ifndef LM_MODEL_H
#define LM_MODEL_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t fuel;
    uint8_t cost;
    uint8_t cap;
    uint8_t prio;
    uint8_t pol;
} LmScenarioParams;

typedef struct {
    int64_t offered;
    int64_t deployed;
    int64_t lent;
    int64_t rejected;
    int64_t lost;
    int64_t stored;
} LmLedger;

typedef struct {
    int32_t offered_u;
    int32_t deployed_u;
    int32_t lent_u;
    int32_t rejected_u;
    int32_t lost_u;
    int32_t stored_u;
    int32_t burn_area_bp;
    int32_t response_min;
    int32_t fatigue_loss_bp;
    uint8_t reject_reason;
} LmPairOutcome;

int64_t lm_add_i64(int64_t a, int64_t b, bool *overflow);
int64_t lm_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow);
bool lm_ledger_balanced(const LmLedger *l);
LmPairOutcome lm_eval_pair(const LmEntity *src, const LmEntity *dst,
                           const LmScenarioParams *sc, uint64_t pair_seed);
bool lm_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok);

#endif
