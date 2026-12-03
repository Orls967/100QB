#ifndef EP_PAIRS_H
#define EP_PAIRS_H

#include "model.h"
#include <stdbool.h>
#include <stdint.h>

#define EP_BITMAP_WORDS (((EP_NUM_ENTITIES * EP_NUM_ENTITIES) + 63U) / 64U)

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint32_t count;
} EpPairTable;

typedef struct {
    uint64_t bits[EP_BITMAP_WORDS];
} EpPairBitmap;

typedef struct {
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_ledgers;
    uint32_t non_finite;
    uint32_t oob;
    EpLedger ledger;
    double exchange_fulfillment_ratio;
    double viable_end_ratio;
    double dispatched_fail_ratio;
    double transit_loss_rate;
    double duplicate_coverage_idx;
    int32_t eco_fulfill_bp[EP_NUM_ECOSYSTEMS];
} EpScenarioEval;

bool ep_pair_table_build(EpPairTable *pt);
void ep_pair_table_free(EpPairTable *pt);
void ep_bitmap_clear(EpPairBitmap *bm);
void ep_bitmap_set(EpPairBitmap *bm, uint16_t i, uint16_t j);
bool ep_bitmap_get(const EpPairBitmap *bm, uint16_t i, uint16_t j);
void ep_run_all_pairs_scenario(const EpRegistry *reg, const EpPairTable *pt,
                               const EpScenarioParams *sc, uint64_t seed_offset,
                               EpPairBitmap *bm, EpScenarioEval *out);
bool ep_test_hole_negative_control(const EpRegistry *reg, const EpPairTable *pt);
bool ep_test_pair_sensitivity(const EpRegistry *reg, const EpPairTable *pt);

#endif
