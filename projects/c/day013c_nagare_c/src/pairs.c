#include "pairs.h"

#include <stdlib.h>
#include <string.h>

static uint64_t popcount_u64(uint64_t x) {
    uint64_t c = 0;
    while (x) {
        x &= (x - 1ULL);
        c++;
    }
    return c;
}

int ng_pairs_init(NgPairTable *pt, const NgRegistry *reg) {
    memset(pt, 0, sizeof(*pt));
    pt->count = NG_NUM_PAIRS;
    pt->src_id = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    pt->dst_id = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    pt->src_eco = (uint8_t *)malloc((size_t)pt->count * sizeof(uint8_t));
    pt->dst_eco = (uint8_t *)malloc((size_t)pt->count * sizeof(uint8_t));
    if (!pt->src_id || !pt->dst_id || !pt->src_eco || !pt->dst_eco) {
        ng_pairs_free(pt);
        return 0;
    }

    uint64_t idx = 0;
    for (int i = 0; i < NG_NUM_ENTITIES; ++i) {
        uint8_t se = (uint8_t)reg->entities[i].eco_id;
        for (int j = 0; j < NG_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src_id[idx] = (uint16_t)i;
            pt->dst_id[idx] = (uint16_t)j;
            pt->src_eco[idx] = se;
            pt->dst_eco[idx] = (uint8_t)reg->entities[j].eco_id;
            idx++;
        }
    }

    for (int e1 = 0; e1 < NG_NUM_ECOSYSTEMS; ++e1) {
        pt->eco_base_offer[e1] = (int64_t)(120.0 * reg->ecosystems[e1].liquidity_scale);
        for (int e2 = 0; e2 < NG_NUM_ECOSYSTEMS; ++e2) {
            pt->eco_aff[e1][e2] = ng_eco_pair_affinity(&reg->ecosystems[e1], &reg->ecosystems[e2]);
        }
    }
    return 1;
}

void ng_pairs_free(NgPairTable *pt) {
    free(pt->src_id);
    free(pt->dst_id);
    free(pt->src_eco);
    free(pt->dst_eco);
    memset(pt, 0, sizeof(*pt));
}

int ng_pairs_verify_bitmap(const NgPairTable *pt, uint64_t *bitmap, uint64_t *out_observed,
                           uint64_t *out_missing, uint64_t *out_self) {
    memset(bitmap, 0, (size_t)NG_BITMAP_WORDS * sizeof(uint64_t));
    uint64_t observed = 0;
    uint64_t self_cnt = 0;
    for (uint64_t idx = 0; idx < pt->count; ++idx) {
        uint32_t s = pt->src_id[idx];
        uint32_t d = pt->dst_id[idx];
        if (s == d) {
            self_cnt++;
            continue;
        }
        uint64_t bit_idx = (uint64_t)s * (uint64_t)NG_NUM_ENTITIES + (uint64_t)d;
        uint64_t word = bit_idx >> 6;
        uint64_t mask = 1ULL << (bit_idx & 63ULL);
        if ((bitmap[word] & mask) == 0ULL) {
            bitmap[word] |= mask;
            observed++;
        }
    }

    uint64_t pop = 0;
    for (uint64_t w = 0; w < NG_BITMAP_WORDS; ++w) {
        pop += popcount_u64(bitmap[w]);
    }

    uint64_t missing = (NG_NUM_PAIRS > observed) ? (NG_NUM_PAIRS - observed) : 0ULL;
    if (out_observed) *out_observed = observed;
    if (out_missing) *out_missing = missing;
    if (out_self) *out_self = self_cnt;
    return (observed == NG_NUM_PAIRS && pop == NG_NUM_PAIRS && missing == 0ULL && self_cnt == 0ULL) ? 1 : 0;
}
