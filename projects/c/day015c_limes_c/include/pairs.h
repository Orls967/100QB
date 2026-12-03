#ifndef LM_PAIRS_H
#define LM_PAIRS_H

#include "model.h"
#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

#define LM_BITMAP_WORDS ((LM_NUM_ENTITIES * LM_NUM_ENTITIES + 63U) / 64U)

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint32_t count;
} LmPairTable;

typedef struct {
    uint64_t bits[LM_BITMAP_WORDS];
} LmPairBitmap;

typedef struct {
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_ledgers;
    uint32_t non_finite;
    uint32_t oob;
    LmLedger ledger;
    double deployed_ratio;
    double burn_area_ratio;
    double response_min;
    double fatigue_loss_rate;
    double deploy_cost_idx;
    int32_t eco_deployed_bp[LM_NUM_ECOSYSTEMS];
} LmScenarioEval;

bool lm_pair_table_build(LmPairTable *pt);
void lm_pair_table_free(LmPairTable *pt);
void lm_bitmap_clear(LmPairBitmap *bm);
void lm_bitmap_set(LmPairBitmap *bm, uint16_t i, uint16_t j);
bool lm_bitmap_get(const LmPairBitmap *bm, uint16_t i, uint16_t j);
void lm_run_all_pairs_scenario(const LmRegistry *reg, const LmPairTable *pt,
                               const LmScenarioParams *sc, uint64_t seed_offset,
                               LmPairBitmap *bm, LmScenarioEval *out);
bool lm_test_holed_pair_negative_control(const LmRegistry *reg, const LmPairTable *pt,
                                         uint64_t *missing_out);
bool lm_test_pair_entity_sensitivity(const LmRegistry *reg);

#endif
