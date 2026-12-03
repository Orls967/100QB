#ifndef HS_MODEL_H
#define HS_MODEL_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t tide;
    uint8_t cost;
    uint8_t cap;
    uint8_t prio;
    uint8_t pol;
} HsScenarioParams;

typedef struct {
    int64_t offered;
    int64_t used;
    int64_t diverted;
    int64_t rejected;
    int64_t lost;
    int64_t queued;
} HsLedger;

typedef struct {
    int32_t offered_u;
    int32_t used_u;
    int32_t diverted_u;
    int32_t rejected_u;
    int32_t lost_u;
    int32_t queued_u;
    int32_t wait_min;
    int32_t bunch_bp;
    int32_t demurrage_bp;
    uint8_t reject_reason;
} HsPairOutcome;

int64_t hs_add_i64(int64_t a, int64_t b, bool *overflow);
int64_t hs_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow);
bool hs_ledger_balanced(const HsLedger *l);
HsPairOutcome hs_eval_pair(const HsEntity *src, const HsEntity *dst,
                           const HsScenarioParams *sc, uint64_t pair_seed);
bool hs_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok);

#endif
