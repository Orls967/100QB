#ifndef NG_PAIRS_H
#define NG_PAIRS_H

#include "nagare.h"
#include "registry.h"

typedef struct {
    uint16_t *src_id;
    uint16_t *dst_id;
    uint8_t *src_eco;
    uint8_t *dst_eco;
    uint64_t count;
    double eco_aff[NG_NUM_ECOSYSTEMS][NG_NUM_ECOSYSTEMS];
    int64_t eco_base_offer[NG_NUM_ECOSYSTEMS];
} NgPairTable;

int ng_pairs_init(NgPairTable *pt, const NgRegistry *reg);
void ng_pairs_free(NgPairTable *pt);
int ng_pairs_verify_bitmap(const NgPairTable *pt, uint64_t *bitmap, uint64_t *out_observed,
                           uint64_t *out_missing, uint64_t *out_self);

#endif /* NG_PAIRS_H */
