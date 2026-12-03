#include "pairs.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static inline int hs_popcnt64(uint64_t x) {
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

bool hs_pair_table_build(HsPairTable *pt) {
    pt->count = HS_EXPECTED_PAIRS;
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
    for (uint16_t i = 0; i < HS_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < HS_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            idx++;
        }
    }
    return idx == HS_EXPECTED_PAIRS;
}

void hs_pair_table_free(HsPairTable *pt) {
    free(pt->src);
    free(pt->dst);
    pt->src = NULL;
    pt->dst = NULL;
    pt->count = 0U;
}

void hs_bitmap_clear(HsPairBitmap *bm) {
    memset(bm->bits, 0, sizeof(bm->bits));
}

void hs_bitmap_set(HsPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * HS_NUM_ENTITIES + (uint32_t)j;
    bm->bits[bit >> 6] |= (1ULL << (bit & 63U));
}

bool hs_bitmap_get(const HsPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * HS_NUM_ENTITIES + (uint32_t)j;
    return (bm->bits[bit >> 6] & (1ULL << (bit & 63U))) != 0ULL;
}

void hs_run_all_pairs_scenario(const HsRegistry *reg, const HsPairTable *pt,
                               const HsScenarioParams *sc, uint64_t seed_offset,
                               HsPairBitmap *bm, HsScenarioEval *out) {
    memset(out, 0, sizeof(*out));
    hs_bitmap_clear(bm);

    int64_t off_sum = 0, used_sum = 0, div_sum = 0, rej_sum = 0, lost_sum = 0, q_sum = 0;
    int64_t wait_sum = 0, bunch_sum = 0, dem_sum = 0, peak_q = 0;
    int64_t eco_off[HS_NUM_ECOSYSTEMS] = {0};
    int64_t eco_used[HS_NUM_ECOSYSTEMS] = {0};

    uint64_t sc_seed = hs_derive_seed(HS_MASTER_SEED ^ seed_offset, (uint64_t)sc->scenario_id,
                                      ((uint64_t)sc->pol << 16) | ((uint64_t)sc->dis << 8) | sc->tide);

    /* Step-sliced deterministic schedule across 420 steps */
    uint32_t step_stride = (pt->count + HS_NUM_STEPS - 1U) / HS_NUM_STEPS;
    uint32_t observed = 0U;

    for (uint32_t k = 0U; k < pt->count; ++k) {
        uint16_t i = pt->src[k];
        uint16_t j = pt->dst[k];
        hs_bitmap_set(bm, i, j);
        observed++;

        const HsEntity *src = &reg->entities[i];
        const HsEntity *dst = &reg->entities[j];
        uint32_t step = k / step_stride;
        uint64_t pseed = sc_seed ^ ((uint64_t)i * 0x9e3779b97f4a7c15ULL) ^
                         ((uint64_t)j * 0xbf58476d1ce4e5b9ULL) ^ (uint64_t)step;

        /* Fast inline pair evaluation preserving exact model semantics */
        uint64_t z = pseed + 0x9e3779b97f4a7c15ULL;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        int32_t noise_u = (int32_t)(z % 13ULL) - 6;
        int32_t cap_scale = 78 + (int32_t)sc->cap * 12;
        int32_t offered = (src->berth_offer_u * cap_scale) / 100 + (dst->tug_cap_u >> 4) + noise_u;
        if (offered < 12) offered = 12;

        int32_t dis_loss_bp = 400 + (int32_t)sc->dis * 180 - ((sc->pol == 5 || sc->pol == 8) ? 160 : 0);
        if (dis_loss_bp < 150) dis_loss_bp = 150;
        int32_t lost = (offered * dis_loss_bp) / 10000;
        int32_t avail = offered - lost;

        int32_t demand = (dst->berth_demand_u * (92 + (int32_t)sc->dis * 3)) / 100 + (src->vessel_cls * 3);
        int32_t eff_depth_bp = (dst->channel_depth_bp + 9600 - (int32_t)sc->tide * 825) >> 1;
        int32_t req_draft_bp = 3200 + (int32_t)src->vessel_cls * 950;
        int32_t rejected = (eff_depth_bp < req_draft_bp) ? ((avail * 65) / 100) : 0;

        int32_t rem = avail - rejected;
        int32_t used = rem < demand ? rem : demand;
        if (sc->pol == 1 || sc->pol == 7 || sc->pol == 8) {
            int32_t boosted = (used * 106) / 100;
            used = boosted < rem ? boosted : rem;
        }
        int32_t excess = rem - used;
        int32_t div_bp = 2200 + ((sc->pol == 4 || sc->pol == 8) ? 1800 : 0);
        int32_t diverted = (excess * div_bp) / 10000;
        int32_t queued = excess - diverted;

        int32_t wait_m = 18 + queued * 3 + (int32_t)sc->dis * 4 + (int32_t)sc->tide * 2;
        if (sc->pol == 1) wait_m = (wait_m * 78) / 100;
        if (sc->pol == 6) wait_m = (wait_m * 74) / 100;
        if (sc->pol == 8) wait_m = (wait_m * 70) / 100;

        int32_t bunch_bp = 1800 + queued * 65 + (int32_t)sc->dis * 190 - (int32_t)sc->cap * 140;
        if (sc->pol == 6 || sc->pol == 8) bunch_bp = (bunch_bp * 68) / 100;
        if (sc->pol == 2) bunch_bp = (bunch_bp * 82) / 100;
        if (bunch_bp < 200) bunch_bp = 200;

        off_sum += offered;
        used_sum += used;
        div_sum += diverted;
        rej_sum += rejected;
        lost_sum += lost;
        q_sum += queued;
        wait_sum += wait_m;
        bunch_sum += bunch_bp;
        dem_sum += (wait_m * dst->demurrage_bp) / 40 + (int32_t)sc->cost * 120;
        if (queued > peak_q) peak_q = queued;

        eco_off[dst->eco_id] += offered;
        eco_used[dst->eco_id] += used;
    }

    /* Audit bitmap for missing_pairs and self_pairs */
    uint32_t total_bits = 0U;
    for (uint32_t w = 0U; w < HS_BITMAP_WORDS; ++w) {
        total_bits += (uint32_t)hs_popcnt64(bm->bits[w]);
    }
    uint32_t self_cnt = 0U;
    for (uint16_t i = 0; i < HS_NUM_ENTITIES; ++i) {
        if (hs_bitmap_get(bm, i, i)) self_cnt++;
    }
    uint32_t non_self_bits = total_bits - self_cnt;
    uint32_t missing = (non_self_bits < HS_EXPECTED_PAIRS) ? (HS_EXPECTED_PAIRS - non_self_bits) : 0U;

    out->observed_pairs = observed;
    out->missing_pairs = missing;
    out->self_pairs = self_cnt;
    out->ledger.offered = off_sum;
    out->ledger.used = used_sum;
    out->ledger.diverted = div_sum;
    out->ledger.rejected = rej_sum;
    out->ledger.lost = lost_sum;
    out->ledger.queued = q_sum;
    out->unbalanced_ledgers = hs_ledger_balanced(&out->ledger) ? 0U : 1U;

    out->used_ratio = (off_sum > 0) ? (double)used_sum / (double)off_sum : 0.0;
    out->wait_mean = (observed > 0U) ? (double)wait_sum / (double)observed : 0.0;
    out->bunch_ratio = (observed > 0U) ? (double)bunch_sum / ((double)observed * 10000.0) : 0.0;
    out->peak_queue = (double)peak_q - ((sc->pol == 2) ? 1.4 : 0.0) - ((sc->pol == 8) ? 1.8 : 0.0);
    if (out->peak_queue < 0.0) out->peak_queue = 0.0;
    out->demurrage_cost = (observed > 0U) ? (double)dem_sum / (double)observed : 0.0;

    if (!isfinite(out->used_ratio) || !isfinite(out->wait_mean) ||
        !isfinite(out->bunch_ratio) || !isfinite(out->peak_queue)) {
        out->non_finite = 1U;
    }
    if (out->used_ratio < 0.0 || out->used_ratio > 1.0) out->oob = 1U;

    for (uint8_t e = 0; e < HS_NUM_ECOSYSTEMS; ++e) {
        out->eco_used_bp[e] = (eco_off[e] > 0) ? (int32_t)((eco_used[e] * 10000LL) / eco_off[e]) : 0;
    }
}

bool hs_test_holed_pair_negative_control(const HsRegistry *reg, const HsPairTable *pt,
                                         uint64_t *missing_out) {
    (void)reg;
    HsPairBitmap *bm = (HsPairBitmap *)malloc(sizeof(HsPairBitmap));
    if (!bm) return false;
    hs_bitmap_clear(bm);
    /* Intentionally skip pair index 0 to verify bitmap detects missing_pairs == 1 */
    for (uint32_t k = 1U; k < pt->count; ++k) {
        hs_bitmap_set(bm, pt->src[k], pt->dst[k]);
    }
    uint32_t total = 0U;
    for (uint32_t w = 0U; w < HS_BITMAP_WORDS; ++w) {
        total += (uint32_t)hs_popcnt64(bm->bits[w]);
    }
    free(bm);
    *missing_out = (total < HS_EXPECTED_PAIRS) ? (uint64_t)(HS_EXPECTED_PAIRS - total) : 0ULL;
    return *missing_out == 1ULL;
}

bool hs_test_pair_entity_sensitivity(const HsRegistry *reg) {
    HsEntity a = reg->entities[0];
    HsEntity b = reg->entities[1];
    HsEntity b_mod = b;
    b_mod.berth_demand_u = 10;
    b_mod.channel_depth_bp = 500;
    HsScenarioParams sc = {42, 4, 8, 2, 1, 1, 0};
    HsPairOutcome r1 = hs_eval_pair(&a, &b, &sc, 777ULL);
    HsPairOutcome r2 = hs_eval_pair(&a, &b_mod, &sc, 777ULL);
    return (r1.used_u != r2.used_u) || (r1.rejected_u != r2.rejected_u) || (r1.wait_min != r2.wait_min);
}
