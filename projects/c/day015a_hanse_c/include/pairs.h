#ifndef HS_PAIRS_H
#define HS_PAIRS_H

#include "model.h"
#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

#define HS_BITMAP_WORDS ((HS_NUM_ENTITIES * HS_NUM_ENTITIES + 63U) / 64U)

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint32_t count;
} HsPairTable;

typedef struct {
    uint64_t bits[HS_BITMAP_WORDS];
} HsPairBitmap;

typedef struct {
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_ledgers;
    uint32_t non_finite;
    uint32_t oob;
    HsLedger ledger;
    double used_ratio;
    double wait_mean;
    double bunch_ratio;
    double peak_queue;
    double demurrage_cost;
    int32_t eco_used_bp[HS_NUM_ECOSYSTEMS];
} HsScenarioEval;

bool hs_pair_table_build(HsPairTable *pt);
void hs_pair_table_free(HsPairTable *pt);
void hs_bitmap_clear(HsPairBitmap *bm);
void hs_bitmap_set(HsPairBitmap *bm, uint16_t i, uint16_t j);
bool hs_bitmap_get(const HsPairBitmap *bm, uint16_t i, uint16_t j);
void hs_run_all_pairs_scenario(const HsRegistry *reg, const HsPairTable *pt,
                               const HsScenarioParams *sc, uint64_t seed_offset,
                               HsPairBitmap *bm, HsScenarioEval *out);
bool hs_test_holed_pair_negative_control(const HsRegistry *reg, const HsPairTable *pt,
                                         uint64_t *missing_out);
bool hs_test_pair_entity_sensitivity(const HsRegistry *reg);

#endif
