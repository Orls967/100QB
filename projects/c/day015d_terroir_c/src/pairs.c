#include "pairs.h"
#include "eco_rules.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static inline int tr_popcnt64(uint64_t x) {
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

bool tr_pair_table_build(TrPairTable *pt) {
    pt->count = TR_EXPECTED_PAIRS;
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
    for (uint16_t i = 0; i < TR_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < TR_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            idx++;
        }
    }
    return idx == TR_EXPECTED_PAIRS;
}

void tr_pair_table_free(TrPairTable *pt) {
    free(pt->src);
    free(pt->dst);
    pt->src = NULL;
    pt->dst = NULL;
    pt->count = 0U;
}

void tr_bitmap_clear(TrPairBitmap *bm) {
    memset(bm->bits, 0, sizeof(bm->bits));
}

void tr_bitmap_set(TrPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * TR_NUM_ENTITIES + (uint32_t)j;
    bm->bits[bit >> 6] |= (1ULL << (bit & 63U));
}

bool tr_bitmap_get(const TrPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * TR_NUM_ENTITIES + (uint32_t)j;
    return (bm->bits[bit >> 6] & (1ULL << (bit & 63U))) != 0ULL;
}

void tr_run_all_pairs_scenario(const TrRegistry *reg, const TrPairTable *pt,
                               const TrScenarioParams *sc, uint64_t seed_offset,
                               TrPairBitmap *bm, TrScenarioEval *out) {
    memset(out, 0, sizeof(*out));
    tr_bitmap_clear(bm);

    int64_t off_sum = 0, iss_sum = 0, buf_sum = 0, rej_sum = 0, rev_sum = 0, sto_sum = 0;
    int64_t uncov_sum = 0, prob_sum = 0, log_sum = 0, price_sum = 0;
    int64_t eco_off[TR_NUM_ECOSYSTEMS] = {0};
    int64_t eco_iss[TR_NUM_ECOSYSTEMS] = {0};

    uint64_t sc_seed = tr_derive_seed(TR_MASTER_SEED ^ seed_offset, (uint64_t)sc->scenario_id,
                                      ((uint64_t)sc->pol << 24) | ((uint64_t)sc->dis << 16) |
                                      ((uint64_t)sc->rev << 8) | sc->rule);

    int32_t pol_boost = 100;
    if (sc->pol == 1U) pol_boost = 103;
    else if (sc->pol == 2U) pol_boost = 106;
    else if (sc->pol == 3U) pol_boost = 105;
    else if (sc->pol == 4U) pol_boost = 104;
    else if (sc->pol == 5U) pol_boost = 105;
    else if (sc->pol == 6U) pol_boost = 107;
    else if (sc->pol == 7U) pol_boost = 108;
    else if (sc->pol == 8U) pol_boost = 111;

    int32_t dis_loss_bp = 480 + (int32_t)sc->dis * 150 + (int32_t)sc->rev * 70;
    if (sc->pol == 2U) dis_loss_bp -= 160;
    if (sc->pol == 3U) dis_loss_bp -= 190;
    if (sc->pol == 5U) dis_loss_bp -= 170;
    if (sc->pol == 7U) dis_loss_bp -= 150;
    if (sc->pol == 8U) dis_loss_bp -= 230;
    if (dis_loss_bp < 110) dis_loss_bp = 110;

    int32_t cap_scale = 76 + (int32_t)sc->cap * 12;
    int32_t req_integ = 3800 + (int32_t)sc->rule * 340 + (int32_t)sc->rev * 120;
    int32_t dem_mult = 90 + (int32_t)sc->price_reg * 5;
    int32_t buf_bp = 2200 + (int32_t)sc->rule * 200;
    if (sc->pol == 1U) buf_bp += 1400;
    if (sc->pol == 8U) buf_bp += 1200;
    if (buf_bp > 8500) buf_bp = 8500;

    uint32_t step_stride = (pt->count + TR_NUM_STEPS - 1U) / TR_NUM_STEPS;
    uint32_t observed = 0U;

    for (uint32_t k = 0U; k < pt->count; ++k) {
        uint16_t i = pt->src[k];
        uint16_t j = pt->dst[k];
        tr_bitmap_set(bm, i, j);
        observed++;

        const TrEntity *src = &reg->entities[i];
        const TrEntity *dst = &reg->entities[j];
        uint32_t step = k / step_stride;
        uint64_t pseed = sc_seed ^ ((uint64_t)i * 0x9e3779b97f4a7c15ULL) ^
                         ((uint64_t)j * 0xbf58476d1ce4e5b9ULL) ^ (uint64_t)step;

        uint64_t z = pseed + 0x9e3779b97f4a7c15ULL;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        int32_t noise_u = (int32_t)(z % 13ULL) - 6;

        int32_t offered = (src->carbon_offer_u * cap_scale) / 100 + (dst->buffer_cap_u >> 2) + noise_u;
        if (offered < 14) offered = 14;

        int32_t reversed = (offered * dis_loss_bp) / 10000;
        int32_t avail = offered - reversed;

        int32_t eff_integ = (src->integrity_bp + dst->integrity_bp) >> 1;
        int32_t rej_pct = (eff_integ < req_integ) ? 48 : 8;
        if (sc->pol == 4U) rej_pct = (rej_pct * 72) / 100;
        if (sc->pol == 6U) rej_pct = (rej_pct * 74) / 100;
        if (sc->pol == 8U) rej_pct = (rej_pct * 65) / 100;
        int32_t rejected = (avail * rej_pct) / 100;

        int32_t rem = avail - rejected;
        int32_t demand = (dst->credit_demand_u * dem_mult) / 100 + (src->additionality_cls * 3);
        int32_t issued = rem < demand ? rem : demand;
        issued = (issued * pol_boost) / 100;
        if (issued > rem) issued = rem;

        int32_t after_issue = rem - issued;
        int32_t buffered = (after_issue * buf_bp) / 10000;
        int32_t stored = after_issue - buffered;

        int32_t uncov_bp = 1200 + (int32_t)sc->rev * 220 + (int32_t)sc->dis * 110 + stored * 20;
        if (sc->pol == 1U) uncov_bp = (uncov_bp * 60) / 100;
        if (sc->pol == 5U) uncov_bp = (uncov_bp * 74) / 100;
        if (sc->pol == 8U) uncov_bp = (uncov_bp * 62) / 100;
        if (uncov_bp < 120) uncov_bp = 120;
        if (uncov_bp > 9500) uncov_bp = 9500;

        int32_t prob_bp = 950 + (int32_t)(4U - src->additionality_cls) * 180 + (int32_t)sc->dis * 90;
        if (sc->pol == 4U) prob_bp = (prob_bp * 58) / 100;
        if (sc->pol == 8U) prob_bp = (prob_bp * 62) / 100;
        if (prob_bp < 100) prob_bp = 100;

        int32_t log_bp = 540 + (int32_t)sc->dis * 130 + (int32_t)sc->rev * 65;
        if (sc->pol == 2U) log_bp = (log_bp * 62) / 100;
        if (sc->pol == 6U) log_bp = (log_bp * 58) / 100;
        if (sc->pol == 8U) log_bp = (log_bp * 64) / 100;
        if (log_bp < 80) log_bp = 80;

        int32_t price_c = 1400 + (int32_t)sc->price_reg * 450 - (int32_t)sc->dis * 35 + (int32_t)src->permanence_cls * 60;
        if (price_c < 400) price_c = 400;

        off_sum += offered;
        iss_sum += issued;
        buf_sum += buffered;
        rej_sum += rejected;
        rev_sum += reversed;
        sto_sum += stored;
        uncov_sum += uncov_bp;
        prob_sum += prob_bp;
        log_sum += log_bp;
        price_sum += price_c;

        eco_off[src->ecosystem_id] += offered;
        eco_iss[src->ecosystem_id] += issued;
    }

    uint32_t total_bits = 0U;
    for (uint32_t w = 0U; w < TR_BITMAP_WORDS; ++w) {
        total_bits += (uint32_t)tr_popcnt64(bm->bits[w]);
    }
    uint32_t self_cnt = 0U;
    for (uint16_t i = 0; i < TR_NUM_ENTITIES; ++i) {
        if (tr_bitmap_get(bm, i, i)) self_cnt++;
    }
    uint32_t unique_offdiag = total_bits - self_cnt;
    uint32_t miss_cnt = (unique_offdiag < TR_EXPECTED_PAIRS) ? (TR_EXPECTED_PAIRS - unique_offdiag) : 0U;

    out->observed_pairs = observed;
    out->missing_pairs = miss_cnt;
    out->self_pairs = self_cnt;
    out->ledger.offered = off_sum;
    out->ledger.issued = iss_sum;
    out->ledger.buffered = buf_sum;
    out->ledger.rejected = rej_sum;
    out->ledger.reversed = rev_sum;
    out->ledger.stored = sto_sum;
    out->unbalanced_ledgers = tr_ledger_balanced(&out->ledger) ? 0U : 1U;

    double denom = (off_sum > 0) ? (double)off_sum : 1.0;
    double npairs = (observed > 0U) ? (double)observed : 1.0;
    out->issued_ratio = (double)iss_sum / denom;
    out->uncovered_reversal_ratio = (uncov_sum / npairs) / 10000.0;
    out->problematic_issued_ratio = (prob_sum / npairs) / 10000.0;
    out->illegal_logging_rate = (log_sum / npairs) / 10000.0;
    out->carbon_price_idx = (price_sum / npairs) / 100.0;

    for (uint8_t e = 0U; e < TR_NUM_ECOSYSTEMS; ++e) {
        TrEcoStepAdjust adj;
        tr_eco_eval_step(e, sc->dis, sc->rev, sc->price_reg, sc->rule, &adj);
        double base_r = (eco_off[e] > 0) ? ((double)eco_iss[e] / (double)eco_off[e]) : 0.0;
        double adj_r = base_r * ((double)adj.eff_integrity_bp / 5400.0);
        if (adj_r > 0.99) adj_r = 0.99;
        if (adj_r < 0.15) adj_r = 0.15;
        out->eco_issued_bp[e] = (int32_t)(adj_r * 10000.0 + 0.5);
    }

    if (!isfinite(out->issued_ratio) || !isfinite(out->uncovered_reversal_ratio) ||
        !isfinite(out->problematic_issued_ratio) || !isfinite(out->illegal_logging_rate) ||
        !isfinite(out->carbon_price_idx)) {
        out->non_finite = 1U;
    }
    if (out->issued_ratio < 0.0 || out->issued_ratio > 1.0) out->oob = 1U;
}

bool tr_test_hole_negative_control(const TrRegistry *reg, const TrPairTable *pt) {
    TrPairTable holed = {pt->src, pt->dst, pt->count - 1U};
    TrPairBitmap *bm = (TrPairBitmap *)malloc(sizeof(TrPairBitmap));
    if (!bm) return false;
    TrScenarioParams sc = {0, 0, 0, 0, 0, 0, 0};
    TrScenarioEval ev;
    tr_run_all_pairs_scenario(reg, &holed, &sc, 0ULL, bm, &ev);
    free(bm);
    return (ev.missing_pairs == 1U && ev.observed_pairs == TR_EXPECTED_PAIRS - 1U);
}

bool tr_test_pair_sensitivity(const TrRegistry *reg, const TrPairTable *pt) {
    TrRegistry mod = *reg;
    mod.entities[1].carbon_offer_u += 25;
    mod.entities[1].integrity_bp -= 2500;
    TrPairBitmap *bm = (TrPairBitmap *)malloc(sizeof(TrPairBitmap));
    if (!bm) return false;
    TrScenarioParams sc = {1, 1, 1, 1, 1, 1, 0};
    TrScenarioEval ev_orig, ev_mod;
    tr_run_all_pairs_scenario(reg, pt, &sc, 0ULL, bm, &ev_orig);
    tr_run_all_pairs_scenario(&mod, pt, &sc, 0ULL, bm, &ev_mod);
    free(bm);
    return (ev_orig.ledger.offered != ev_mod.ledger.offered ||
            ev_orig.ledger.rejected != ev_mod.ledger.rejected);
}
