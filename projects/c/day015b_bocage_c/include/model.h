#ifndef BC_MODEL_H
#define BC_MODEL_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t phen;
    uint8_t cost;
    uint8_t cap;
    uint8_t route;
    uint8_t pol;
} BcScenarioParams;

typedef struct {
    int64_t offered;
    int64_t served;
    int64_t relocated;
    int64_t rejected;
    int64_t lost;
    int64_t stored;
} BcLedger;

typedef struct {
    int32_t offered_u;
    int32_t served_u;
    int32_t relocated_u;
    int32_t rejected_u;
    int32_t lost_u;
    int32_t stored_u;
    int32_t nectar_gap_days;
    int32_t mortality_bp;
    int32_t excess_density_bp;
    uint8_t reject_reason;
} BcPairOutcome;

int64_t bc_add_i64(int64_t a, int64_t b, bool *overflow);
int64_t bc_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow);
bool bc_ledger_balanced(const BcLedger *l);
BcPairOutcome bc_eval_pair(const BcEntity *src, const BcEntity *dst,
                           const BcScenarioParams *sc, uint64_t pair_seed);
bool bc_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok);

#endif
