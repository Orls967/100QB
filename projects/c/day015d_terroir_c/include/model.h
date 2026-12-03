#ifndef TR_MODEL_H
#define TR_MODEL_H

#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t scenario_id;
    uint8_t dis;
    uint8_t rev;
    uint8_t price_reg;
    uint8_t cap;
    uint8_t rule;
    uint8_t pol;
} TrScenarioParams;

typedef struct {
    int64_t offered;
    int64_t issued;
    int64_t buffered;
    int64_t rejected;
    int64_t reversed;
    int64_t stored;
} TrLedger;

typedef struct {
    int32_t offered_u;
    int32_t issued_u;
    int32_t buffered_u;
    int32_t rejected_u;
    int32_t reversed_u;
    int32_t stored_u;
    int32_t uncovered_rev_bp;
    int32_t problem_cred_bp;
    int32_t illegal_log_bp;
    int32_t credit_price_cents;
    uint8_t reject_reason;
} TrPairOutcome;

typedef struct {
    int64_t pool_balance_u;
    int64_t total_contributions_u;
    int64_t total_claims_u;
    int64_t uncovered_claims_u;
    uint32_t insolvent_events;
} TrBufferPoolState;

typedef struct {
    uint16_t vintage_year;
    int32_t issued_u;
    int32_t buffered_u;
    int32_t reversed_u;
    uint8_t permanence_cls;
} TrVintageCohort;

int64_t tr_add_i64(int64_t a, int64_t b, bool *overflow);
int64_t tr_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow);
bool tr_ledger_balanced(const TrLedger *l);
bool tr_ledger_add(TrLedger *acc, const TrLedger *delta, bool *overflow);
void tr_buffer_pool_init(TrBufferPoolState *bp, int64_t initial_u);
int64_t tr_buffer_pool_step(TrBufferPoolState *bp, int64_t contrib_u, int64_t reversal_claim_u);
bool tr_vintage_cohort_settle(TrVintageCohort *vc, int32_t reversal_u, TrBufferPoolState *bp);
TrPairOutcome tr_eval_pair(const TrEntity *src, const TrEntity *dst,
                           const TrScenarioParams *sc, uint64_t pair_seed);
bool tr_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok);

#endif
