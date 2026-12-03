#ifndef BC_PAIRS_H
#define BC_PAIRS_H

#include "model.h"
#include "registry.h"
#include <stdbool.h>
#include <stdint.h>

#define BC_BITMAP_WORDS ((BC_NUM_ENTITIES * BC_NUM_ENTITIES + 63U) / 64U)

typedef struct {
    uint16_t *src;
    uint16_t *dst;
    uint32_t count;
} BcPairTable;

typedef struct {
    uint64_t bits[BC_BITMAP_WORDS];
} BcPairBitmap;

typedef struct {
    uint32_t observed_pairs;
    uint32_t missing_pairs;
    uint32_t self_pairs;
    uint32_t unbalanced_ledgers;
    uint32_t non_finite;
    uint32_t oob;
    BcLedger ledger;
    double served_ratio;
    double nectar_gap_mean;
    double mortality_rate;
    double excess_density_ratio;
    double lease_cost_idx;
    int32_t eco_served_bp[BC_NUM_ECOSYSTEMS];
} BcScenarioEval;

bool bc_pair_table_build(BcPairTable *pt);
void bc_pair_table_free(BcPairTable *pt);
void bc_bitmap_clear(BcPairBitmap *bm);
void bc_bitmap_set(BcPairBitmap *bm, uint16_t i, uint16_t j);
bool bc_bitmap_get(const BcPairBitmap *bm, uint16_t i, uint16_t j);
void bc_run_all_pairs_scenario(const BcRegistry *reg, const BcPairTable *pt,
                               const BcScenarioParams *sc, uint64_t seed_offset,
                               BcPairBitmap *bm, BcScenarioEval *out);
bool bc_test_holed_pair_negative_control(const BcRegistry *reg, const BcPairTable *pt,
                                         uint64_t *missing_out);
bool bc_test_pair_entity_sensitivity(const BcRegistry *reg);

#endif
