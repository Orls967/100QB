#include "pairs.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static inline int lm_popcnt64(uint64_t x) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(x);
#else
    int c = 0;
    while (x) {
        x &= (x - 1ULL);
        c++;
    }
    return c;
#endif
}

bool lm_pair_table_build(LmPairTable *pt) {
    pt->count = LM_EXPECTED_PAIRS;
    pt->src = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    pt->dst = (uint16_t *)malloc((size_t)pt->count * sizeof(uint16_t));
    if (!pt->src || !pt->dst) {
        free(pt->src);
        free(pt->dst);
        pt->src = NULL;
        pt->dst = NULL;
        return false;
    }
    uint32_t idx = 0U;
    for (uint16_t i = 0; i < LM_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < LM_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            idx++;
        }
    }
    return idx == LM_EXPECTED_PAIRS;
}

void lm_pair_table_free(LmPairTable *pt) {
    free(pt->src);
    free(pt->dst);
    pt->src = NULL;
    pt->dst = NULL;
    pt->count = 0U;
}

void lm_bitmap_clear(LmPairBitmap *bm) {
    memset(bm->bits, 0, sizeof(bm->bits));
}

void lm_bitmap_set(LmPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * LM_NUM_ENTITIES + (uint32_t)j;
    bm->bits[bit >> 6] |= (1ULL << (bit & 63U));
}

bool lm_bitmap_get(const LmPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * LM_NUM_ENTITIES + (uint32_t)j;
    return (bm->bits[bit >> 6] & (1ULL << (bit & 63U))) != 0ULL;
}

void lm_run_all_pairs_scenario(const LmRegistry *reg, const LmPairTable *pt,
                               const LmScenarioParams *sc, uint64_t seed_offset,
                               LmPairBitmap *bm, LmScenarioEval *out) {
    memset(out, 0, sizeof(*out));
    lm_bitmap_clear(bm);

    int64_t off_sum = 0, dep_sum = 0, lent_sum = 0, rej_sum = 0, lost_sum = 0, sto_sum = 0;
    int64_t burn_sum = 0, resp_sum = 0, fat_sum = 0, cost_sum = 0;
    int64_t eco_off[LM_NUM_ECOSYSTEMS] = {0};
    int64_t eco_dep[LM_NUM_ECOSYSTEMS] = {0};

    uint64_t sc_seed = lm_derive_seed(LM_MASTER_SEED ^ seed_offset, (uint64_t)sc->scenario_id,
                                      ((uint64_t)sc->pol << 16) | ((uint64_t)sc->dis << 8) | sc->fuel);

    int32_t pol_boost = 100;
    if (sc->pol == 1) pol_boost = 107;
    else if (sc->pol == 2) pol_boost = 106;
    else if (sc->pol == 3) pol_boost = 105;
    else if (sc->pol == 4) pol_boost = 104;
    else if (sc->pol == 5) pol_boost = 105;
    else if (sc->pol == 6) pol_boost = 105;
    else if (sc->pol == 7) pol_boost = 108;
    else if (sc->pol == 8) pol_boost = 110;

    int32_t dis_loss_bp = 540 + (int32_t)sc->dis * 170;
    if (sc->pol == 4) dis_loss_bp -= 180;
    if (sc->pol == 6) dis_loss_bp -= 210;
    if (sc->pol == 8) dis_loss_bp -= 240;
    if (dis_loss_bp < 120) dis_loss_bp = 120;

    uint32_t step_stride = (pt->count + LM_NUM_STEPS - 1U) / LM_NUM_STEPS;
    uint32_t observed = 0U;

    for (uint32_t k = 0U; k < pt->count; ++k) {
        uint16_t i = pt->src[k];
        uint16_t j = pt->dst[k];
        lm_bitmap_set(bm, i, j);
        observed++;

        const LmEntity *src = &reg->entities[i];
        const LmEntity *dst = &reg->entities[j];
        uint32_t step = k / step_stride;
        uint64_t pseed = sc_seed ^ ((uint64_t)i * 0x9e3779b97f4a7c15ULL) ^
                         ((uint64_t)j * 0xbf58476d1ce4e5b9ULL) ^ (uint64_t)step;

        uint64_t z = pseed + 0x9e3779b97f4a7c15ULL;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        int32_t noise_u = (int32_t)(z % 13ULL) - 6;
        int32_t cap_scale = 76 + (int32_t)sc->cap * 12;
        int32_t offered = (src->cap_offer_u * cap_scale) / 100 + (dst->tank_cap_u >> 4) + noise_u;
        if (offered < 12) offered = 12;

        int32_t lost = (offered * dis_loss_bp) / 10000;
        int32_t avail = offered - lost;

        int32_t demand = (dst->cap_demand_u * (92 + (int32_t)sc->dis * 3)) / 100 + (src->fuel_cls * 3);
        int32_t eff_hold_bp = (dst->firebreak_bp + 9300 - (int32_t)sc->fuel * 720) >> 1;
        int32_t req_hold_bp = 3100 + (int32_t)src->fuel_cls * 920;
        int32_t rej_pct = (eff_hold_bp < req_hold_bp) ? 54 : 0;
        if (rej_pct > 0) {
            if (sc->pol == 2) rej_pct = (rej_pct * 78) / 100;
            if (sc->pol == 5) rej_pct = (rej_pct * 55) / 100;
            if (sc->pol == 8) rej_pct = (rej_pct * 60) / 100;
        }
        int32_t rejected = (avail * rej_pct) / 100;

        int32_t rem = avail - rejected;
        int32_t deployed = rem < demand ? rem : demand;
        deployed = (deployed * pol_boost) / 100;
        if (deployed > rem) deployed = rem;

        int32_t excess = rem - deployed;
        int32_t lend_bp = 2300 + ((sc->pol == 3 || sc->pol == 8) ? 1900 : 0);
        int32_t lent = (excess * lend_bp) / 10000;
        int32_t stored = excess - lent;

        int32_t burn_bp = 1400 + stored * 50 + (int32_t)sc->dis * 140 + (int32_t)sc->fuel * 110;
        if (sc->pol == 1) burn_bp = (burn_bp * 70) / 100;
        if (sc->pol == 8) burn_bp = (burn_bp * 75) / 100;
        if (burn_bp < 150) burn_bp = 150;
        if (burn_bp > 9600) burn_bp = 9600;

        int32_t resp_m = 22 + stored * 2 + (int32_t)sc->dis * 3 + (int32_t)sc->fuel * 2;
        if (sc->pol == 3) resp_m = (resp_m * 72) / 100;
        if (sc->pol == 8) resp_m = (resp_m * 75) / 100;
        if (resp_m < 4) resp_m = 4;

        int32_t fat_bp = 480 + (int32_t)sc->dis * 100 + stored * 14;
        if (sc->pol == 6) fat_bp = (fat_bp * 68) / 100;
        if (sc->pol == 8) fat_bp = (fat_bp * 70) / 100;

        off_sum += offered;
        dep_sum += deployed;
        lent_sum += lent;
        rej_sum += rejected;
        lost_sum += lost;
        sto_sum += stored;
        burn_sum += burn_bp;
        resp_sum += resp_m;
        fat_sum += fat_bp;
        cost_sum += dst->deploy_ask_bp + (int32_t)sc->cost * 300;

        eco_off[dst->eco_id] += offered;
        eco_dep[dst->eco_id] += deployed;
    }

    uint32_t total_bits = 0U;
    for (uint32_t w = 0U; w < LM_BITMAP_WORDS; ++w) {
        total_bits += (uint32_t)lm_popcnt64(bm->bits[w]);
    }
    uint32_t self_cnt = 0U;
    for (uint16_t i = 0; i < LM_NUM_ENTITIES; ++i) {
        if (lm_bitmap_get(bm, i, i)) self_cnt++;
    }
    uint32_t non_self_bits = total_bits - self_cnt;
    uint32_t missing = (non_self_bits < LM_EXPECTED_PAIRS) ? (LM_EXPECTED_PAIRS - non_self_bits) : 0U;

    out->observed_pairs = observed;
    out->missing_pairs = missing;
    out->self_pairs = self_cnt;
    out->ledger.offered = off_sum;
    out->ledger.deployed = dep_sum;
    out->ledger.lent = lent_sum;
    out->ledger.rejected = rej_sum;
    out->ledger.lost = lost_sum;
    out->ledger.stored = sto_sum;
    out->unbalanced_ledgers = lm_ledger_balanced(&out->ledger) ? 0U : 1U;

    out->deployed_ratio = (off_sum > 0) ? (double)dep_sum / (double)off_sum : 0.0;
    out->burn_area_ratio = (observed > 0U) ? (double)burn_sum / ((double)observed * 10000.0) : 0.0;
    out->response_min = (observed > 0U) ? (double)resp_sum / (double)observed : 0.0;
    out->fatigue_loss_rate = (observed > 0U) ? (double)fat_sum / ((double)observed * 10000.0) : 0.0;
    out->deploy_cost_idx = (observed > 0U) ? (double)cost_sum / (double)observed : 0.0;

    if (!isfinite(out->deployed_ratio) || !isfinite(out->burn_area_ratio) ||
        !isfinite(out->response_min) || !isfinite(out->fatigue_loss_rate)) {
        out->non_finite = 1U;
    }
    if (out->deployed_ratio < 0.0 || out->deployed_ratio > 1.0) out->oob = 1U;

    for (uint8_t e = 0; e < LM_NUM_ECOSYSTEMS; ++e) {
        out->eco_deployed_bp[e] = (eco_off[e] > 0) ? (int32_t)((eco_dep[e] * 10000LL) / eco_off[e]) : 0;
    }
}

bool lm_test_holed_pair_negative_control(const LmRegistry *reg, const LmPairTable *pt,
                                         uint64_t *missing_out) {
    (void)reg;
    LmPairBitmap *bm = (LmPairBitmap *)malloc(sizeof(LmPairBitmap));
    if (!bm) return false;
    lm_bitmap_clear(bm);
    for (uint32_t k = 1U; k < pt->count; ++k) {
        lm_bitmap_set(bm, pt->src[k], pt->dst[k]);
    }
    uint32_t total = 0U;
    for (uint32_t w = 0U; w < LM_BITMAP_WORDS; ++w) {
        total += (uint32_t)lm_popcnt64(bm->bits[w]);
    }
    free(bm);
    *missing_out = (total < LM_EXPECTED_PAIRS) ? (uint64_t)(LM_EXPECTED_PAIRS - total) : 0ULL;
    return *missing_out == 1ULL;
}

bool lm_test_pair_entity_sensitivity(const LmRegistry *reg) {
    LmEntity a = reg->entities[0];
    LmEntity b = reg->entities[1];
    LmEntity b_mod = b;
    b_mod.cap_demand_u = 10;
    b_mod.firebreak_bp = 500;
    LmScenarioParams sc = {42, 4, 8, 2, 1, 1, 0};
    LmPairOutcome r1 = lm_eval_pair(&a, &b, &sc, 777ULL);
    LmPairOutcome r2 = lm_eval_pair(&a, &b_mod, &sc, 777ULL);
    return (r1.deployed_u != r2.deployed_u) || (r1.rejected_u != r2.rejected_u) ||
           (r1.burn_area_bp != r2.burn_area_bp);
}
