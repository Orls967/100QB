#ifndef EP_MODEL_H
#define EP_MODEL_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t dec;
    uint8_t dem;
    uint8_t cap;
    uint8_t rule;
    uint8_t pol;
} EpScenarioParams;

typedef struct {
    int64_t offered;
    int64_t transferred_out;
    int64_t transferred_in;
    int64_t transit_lost;
    int64_t retained;
    int64_t rejected;
    int64_t lost;
    int64_t quarantined;
} EpLedger;

typedef struct {
    int32_t offered_u;
    int32_t transferred_out_u;
    int32_t transferred_in_u;
    int32_t transit_lost_u;
    int32_t retained_u;
    int32_t rejected_u;
    int32_t lost_u;
    int32_t quarantined_u;
    int32_t viable_end_bp;
    int32_t dispatched_fail_bp;
    int32_t dup_backup_bp;
    uint8_t reject_reason;
} EpPairOutcome;

typedef struct {
    int32_t lot_id;
    int32_t viability_bp;
    uint16_t age_steps;
    uint16_t regen_count;
    bool active;
} EpAccessionLot;

int64_t ep_add_i64(int64_t a, int64_t b, bool *overflow);
int64_t ep_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow);
bool ep_ledger_balanced(const EpLedger *l);
bool ep_ledger_add(EpLedger *acc, const EpLedger *delta, bool *overflow);
void ep_lot_step_viability(EpAccessionLot *lot, int32_t decay_bp, int32_t regen_thresh_bp,
                           int32_t regen_boost_bp, bool allow_regen);
EpPairOutcome ep_eval_pair(const EpEntity *src, const EpEntity *dst,
                           const EpScenarioParams *sc, uint64_t pair_seed);
bool ep_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok);

#endif
