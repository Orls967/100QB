#ifndef TR_PAIRS_H
#define TR_PAIRS_H

#include "model.h"
#include <stdbool.h>
#include <stdint.h>

#define TR_BITMAP_WORDS (((TR_NUM_ENTITIES * TR_NUM_ENTITIES) + 63U) / 64U)

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint32_t count;
} TrPairTable;

typedef struct {
    uint64_t bits[TR_BITMAP_WORDS];
} TrPairBitmap;

typedef struct {
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_ledgers;
    uint32_t non_finite;
    uint32_t oob;
    TrLedger ledger;
    double issued_ratio;
    double uncovered_reversal_ratio;
    double problematic_issued_ratio;
    double illegal_logging_rate;
    double carbon_price_idx;
    int32_t eco_issued_bp[TR_NUM_ECOSYSTEMS];
} TrScenarioEval;

bool tr_pair_table_build(TrPairTable *pt);
void tr_pair_table_free(TrPairTable *pt);
void tr_bitmap_clear(TrPairBitmap *bm);
void tr_bitmap_set(TrPairBitmap *bm, uint16_t i, uint16_t j);
bool tr_bitmap_get(const TrPairBitmap *bm, uint16_t i, uint16_t j);
void tr_run_all_pairs_scenario(const TrRegistry *reg, const TrPairTable *pt,
                               const TrScenarioParams *sc, uint64_t seed_offset,
                               TrPairBitmap *bm, TrScenarioEval *out);
bool tr_test_hole_negative_control(const TrRegistry *reg, const TrPairTable *pt);
bool tr_test_pair_sensitivity(const TrRegistry *reg, const TrPairTable *pt);

#endif
