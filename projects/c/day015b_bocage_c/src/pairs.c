#include "pairs.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static inline int bc_popcnt64(uint64_t x) {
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

bool bc_pair_table_build(BcPairTable *pt) {
    pt->count = BC_EXPECTED_PAIRS;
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
    for (uint16_t i = 0; i < BC_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < BC_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            idx++;
        }
    }
    return idx == BC_EXPECTED_PAIRS;
}

void bc_pair_table_free(BcPairTable *pt) {
    free(pt->src);
    free(pt->dst);
    pt->src = NULL;
    pt->dst = NULL;
    pt->count = 0U;
}

void bc_bitmap_clear(BcPairBitmap *bm) {
    memset(bm->bits, 0, sizeof(bm->bits));
}

void bc_bitmap_set(BcPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * BC_NUM_ENTITIES + (uint32_t)j;
    bm->bits[bit >> 6] |= (1ULL << (bit & 63U));
}

bool bc_bitmap_get(const BcPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * BC_NUM_ENTITIES + (uint32_t)j;
    return (bm->bits[bit >> 6] & (1ULL << (bit & 63U))) != 0ULL;
}

void bc_run_all_pairs_scenario(const BcRegistry *reg, const BcPairTable *pt,
                               const BcScenarioParams *sc, uint64_t seed_offset,
                               BcPairBitmap *bm, BcScenarioEval *out) {
    memset(out, 0, sizeof(*out));
    bc_bitmap_clear(bm);

    int64_t off_sum = 0, srv_sum = 0, rel_sum = 0, rej_sum = 0, lost_sum = 0, sto_sum = 0;
    int64_t gap_sum = 0, mort_sum = 0, dens_sum = 0, cost_sum = 0;
    int64_t eco_off[BC_NUM_ECOSYSTEMS] = {0};
    int64_t eco_srv[BC_NUM_ECOSYSTEMS] = {0};

    uint64_t sc_seed = bc_derive_seed(BC_MASTER_SEED ^ seed_offset, (uint64_t)sc->scenario_id,
                                      ((uint64_t)sc->pol << 16) | ((uint64_t)sc->dis << 8) | sc->phen);

    int32_t pol_boost = 100;
    if (sc->pol == 1) pol_boost = 108;
    else if (sc->pol == 2) pol_boost = 106;
    else if (sc->pol == 3) pol_boost = 105;
    else if (sc->pol == 4) pol_boost = 105;
    else if (sc->pol == 5) pol_boost = 104;
    else if (sc->pol == 6) pol_boost = 104;
    else if (sc->pol == 7) pol_boost = 107;
    else if (sc->pol == 8) pol_boost = 110;

    int32_t dis_loss_bp = 550 + (int32_t)sc->dis * 170;
    if (sc->pol == 5) dis_loss_bp -= 210;
    if (sc->pol == 6) dis_loss_bp -= 190;
    if (sc->pol == 8) dis_loss_bp -= 240;
    if (dis_loss_bp < 120) dis_loss_bp = 120;

    uint32_t step_stride = (pt->count + BC_NUM_STEPS - 1U) / BC_NUM_STEPS;
    uint32_t observed = 0U;

    for (uint32_t k = 0U; k < pt->count; ++k) {
        uint16_t i = pt->src[k];
        uint16_t j = pt->dst[k];
        bc_bitmap_set(bm, i, j);
        observed++;

        const BcEntity *src = &reg->entities[i];
        const BcEntity *dst = &reg->entities[j];
        uint32_t step = k / step_stride;
        uint64_t pseed = sc_seed ^ ((uint64_t)i * 0x9e3779b97f4a7c15ULL) ^
                         ((uint64_t)j * 0xbf58476d1ce4e5b9ULL) ^ (uint64_t)step;

        uint64_t z = pseed + 0x9e3779b97f4a7c15ULL;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        int32_t noise_u = (int32_t)(z % 13ULL) - 6;
        int32_t cap_scale = 76 + (int32_t)sc->cap * 12;
        int32_t offered = (src->service_offer_u * cap_scale) / 100 + (dst->hive_cap_u >> 4) + noise_u;
        if (offered < 12) offered = 12;

        int32_t lost = (offered * dis_loss_bp) / 10000;
        int32_t avail = offered - lost;

        int32_t demand = (dst->service_demand_u * (92 + (int32_t)sc->dis * 3)) / 100 + (src->crop_cls * 3);
        int32_t eff_bloom_bp = (dst->bloom_phase_bp + 9400 - (int32_t)sc->phen * 750) >> 1;
        int32_t req_bloom_bp = 3100 + (int32_t)src->crop_cls * 920;
        int32_t rej_pct = (eff_bloom_bp < req_bloom_bp) ? 55 : 0;
        if (rej_pct > 0) {
            if (sc->pol == 2) rej_pct = (rej_pct * 75) / 100;
            if (sc->pol == 3) rej_pct = (rej_pct * 45) / 100;
            if (sc->pol == 8) rej_pct = (rej_pct * 55) / 100;
        }
        int32_t rejected = (avail * rej_pct) / 100;

        int32_t rem = avail - rejected;
        int32_t served = rem < demand ? rem : demand;
        served = (served * pol_boost) / 100;
        if (served > rem) served = rem;

        int32_t excess = rem - served;
        int32_t reloc_bp = 2300 + ((sc->pol == 4 || sc->pol == 8) ? 1900 : 0);
        int32_t relocated = (excess * reloc_bp) / 10000;
        int32_t stored = excess - relocated;

        int32_t gap_d = 10 + (stored >> 1) + (int32_t)sc->phen * 2 + (int32_t)sc->dis;
        if (sc->pol == 1) gap_d = (gap_d * 70) / 100;
        if (sc->pol == 8) gap_d = (gap_d * 74) / 100;

        int32_t mort_bp = 420 + (int32_t)sc->dis * 110 + stored * 12;
        if (sc->pol == 3) mort_bp = (mort_bp * 65) / 100;
        if (sc->pol == 6) mort_bp = (mort_bp * 75) / 100;
        if (sc->pol == 8) mort_bp = (mort_bp * 68) / 100;

        int32_t dens_bp = 1600 + stored * 55 + (int32_t)sc->dis * 130 - (int32_t)sc->cap * 120;
        if (sc->pol == 4) dens_bp = (dens_bp * 68) / 100;
        if (sc->pol == 8) dens_bp = (dens_bp * 72) / 100;
        if (dens_bp < 150) dens_bp = 150;

        off_sum += offered;
        srv_sum += served;
        rel_sum += relocated;
        rej_sum += rejected;
        lost_sum += lost;
        sto_sum += stored;
        gap_sum += gap_d;
        mort_sum += mort_bp;
        dens_sum += dens_bp;
        cost_sum += dst->lease_ask_bp + (int32_t)sc->cost * 300;

        eco_off[dst->eco_id] += offered;
        eco_srv[dst->eco_id] += served;
    }

    uint32_t total_bits = 0U;
    for (uint32_t w = 0U; w < BC_BITMAP_WORDS; ++w) {
        total_bits += (uint32_t)bc_popcnt64(bm->bits[w]);
    }
    uint32_t self_cnt = 0U;
    for (uint16_t i = 0; i < BC_NUM_ENTITIES; ++i) {
        if (bc_bitmap_get(bm, i, i)) self_cnt++;
    }
    uint32_t non_self_bits = total_bits - self_cnt;
    uint32_t missing = (non_self_bits < BC_EXPECTED_PAIRS) ? (BC_EXPECTED_PAIRS - non_self_bits) : 0U;

    out->observed_pairs = observed;
    out->missing_pairs = missing;
    out->self_pairs = self_cnt;
    out->ledger.offered = off_sum;
    out->ledger.served = srv_sum;
    out->ledger.relocated = rel_sum;
    out->ledger.rejected = rej_sum;
    out->ledger.lost = lost_sum;
    out->ledger.stored = sto_sum;
    out->unbalanced_ledgers = bc_ledger_balanced(&out->ledger) ? 0U : 1U;

    out->served_ratio = (off_sum > 0) ? (double)srv_sum / (double)off_sum : 0.0;
    out->nectar_gap_mean = (observed > 0U) ? (double)gap_sum / (double)observed : 0.0;
    out->mortality_rate = (observed > 0U) ? (double)mort_sum / ((double)observed * 10000.0) : 0.0;
    out->excess_density_ratio = (observed > 0U) ? (double)dens_sum / ((double)observed * 10000.0) : 0.0;
    out->lease_cost_idx = (observed > 0U) ? (double)cost_sum / (double)observed : 0.0;

    if (!isfinite(out->served_ratio) || !isfinite(out->nectar_gap_mean) ||
        !isfinite(out->mortality_rate) || !isfinite(out->excess_density_ratio)) {
        out->non_finite = 1U;
    }
    if (out->served_ratio < 0.0 || out->served_ratio > 1.0) out->oob = 1U;

    for (uint8_t e = 0; e < BC_NUM_ECOSYSTEMS; ++e) {
        out->eco_served_bp[e] = (eco_off[e] > 0) ? (int32_t)((eco_srv[e] * 10000LL) / eco_off[e]) : 0;
    }
}

bool bc_test_holed_pair_negative_control(const BcRegistry *reg, const BcPairTable *pt,
                                         uint64_t *missing_out) {
    (void)reg;
    BcPairBitmap *bm = (BcPairBitmap *)malloc(sizeof(BcPairBitmap));
    if (!bm) return false;
    bc_bitmap_clear(bm);
    for (uint32_t k = 1U; k < pt->count; ++k) {
        bc_bitmap_set(bm, pt->src[k], pt->dst[k]);
    }
    uint32_t total = 0U;
    for (uint32_t w = 0U; w < BC_BITMAP_WORDS; ++w) {
        total += (uint32_t)bc_popcnt64(bm->bits[w]);
    }
    free(bm);
    *missing_out = (total < BC_EXPECTED_PAIRS) ? (uint64_t)(BC_EXPECTED_PAIRS - total) : 0ULL;
    return *missing_out == 1ULL;
}

bool bc_test_pair_entity_sensitivity(const BcRegistry *reg) {
    BcEntity a = reg->entities[0];
    BcEntity b = reg->entities[1];
    BcEntity b_mod = b;
    b_mod.service_demand_u = 10;
    b_mod.bloom_phase_bp = 500;
    BcScenarioParams sc = {42, 4, 8, 2, 1, 1, 0};
    BcPairOutcome r1 = bc_eval_pair(&a, &b, &sc, 777ULL);
    BcPairOutcome r2 = bc_eval_pair(&a, &b_mod, &sc, 777ULL);
    return (r1.served_u != r2.served_u) || (r1.rejected_u != r2.rejected_u) ||
           (r1.nectar_gap_days != r2.nectar_gap_days);
}
