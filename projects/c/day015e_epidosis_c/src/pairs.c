#include "pairs.h"
#include "eco_rules.h"
#include "rng.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static inline int ep_popcnt64(uint64_t x) {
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

bool ep_pair_table_build(EpPairTable *pt) {
    pt->count = EP_EXPECTED_PAIRS;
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
    for (uint16_t i = 0; i < EP_NUM_ENTITIES; ++i) {
        for (uint16_t j = 0; j < EP_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            pt->src[idx] = i;
            pt->dst[idx] = j;
            idx++;
        }
    }
    return idx == EP_EXPECTED_PAIRS;
}

void ep_pair_table_free(EpPairTable *pt) {
    free(pt->src);
    free(pt->dst);
    pt->src = NULL;
    pt->dst = NULL;
    pt->count = 0U;
}

void ep_bitmap_clear(EpPairBitmap *bm) {
    memset(bm->bits, 0, sizeof(bm->bits));
}

void ep_bitmap_set(EpPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * EP_NUM_ENTITIES + (uint32_t)j;
    bm->bits[bit >> 6] |= (1ULL << (bit & 63U));
}

bool ep_bitmap_get(const EpPairBitmap *bm, uint16_t i, uint16_t j) {
    uint32_t bit = (uint32_t)i * EP_NUM_ENTITIES + (uint32_t)j;
    return (bm->bits[bit >> 6] & (1ULL << (bit & 63U))) != 0ULL;
}

void ep_run_all_pairs_scenario(const EpRegistry *reg, const EpPairTable *pt,
                               const EpScenarioParams *sc, uint64_t seed_offset,
                               EpPairBitmap *bm, EpScenarioEval *out) {
    memset(out, 0, sizeof(*out));
    ep_bitmap_clear(bm);

    int64_t off_sum = 0, tx_out_sum = 0, tx_in_sum = 0, tr_lost_sum = 0;
    int64_t ret_sum = 0, rej_sum = 0, lost_sum = 0, quar_sum = 0;
    int64_t viab_sum = 0, fail_sum = 0, dup_sum = 0;
    int64_t eco_off[EP_NUM_ECOSYSTEMS] = {0};
    int64_t eco_tx[EP_NUM_ECOSYSTEMS] = {0};

    uint64_t sc_seed = ep_derive_seed(EP_MASTER_SEED ^ seed_offset, (uint64_t)sc->scenario_id,
                                      ((uint64_t)sc->pol << 24) | ((uint64_t)sc->dis << 16) |
                                      ((uint64_t)sc->dec << 8) | sc->rule);

    int32_t pol_boost = 100;
    if (sc->pol == 1U) pol_boost = 104;
    else if (sc->pol == 2U) pol_boost = 105;
    else if (sc->pol == 3U) pol_boost = 105;
    else if (sc->pol == 4U) pol_boost = 110;
    else if (sc->pol == 5U) pol_boost = 104;
    else if (sc->pol == 6U) pol_boost = 107;
    else if (sc->pol == 7U) pol_boost = 106;
    else if (sc->pol == 8U) pol_boost = 112;

    int32_t dis_loss_bp = 420 + (int32_t)sc->dis * 140 + (int32_t)sc->dec * 55;
    if (sc->pol == 3U) dis_loss_bp -= 140;
    if (sc->pol == 7U) dis_loss_bp -= 210;
    if (sc->pol == 8U) dis_loss_bp -= 230;
    if (dis_loss_bp < 90) dis_loss_bp = 90;

    int32_t cap_scale = 76 + (int32_t)sc->cap * 12;
    int32_t req_viab = 4100 + (int32_t)sc->rule * 310 + (int32_t)sc->dec * 140;
    int32_t dem_mult = 88 + (int32_t)sc->dem * 6;
    int32_t tr_loss_bp = 180 + (int32_t)sc->dis * 35;
    if (sc->pol == 7U) tr_loss_bp = (tr_loss_bp * 65) / 100;
    if (sc->pol == 8U) tr_loss_bp = (tr_loss_bp * 60) / 100;

    int32_t quar_bp = 1800 + (int32_t)sc->rule * 180;
    if (sc->pol == 5U) quar_bp += 600;
    if (quar_bp > 7500) quar_bp = 7500;

    int32_t dec_bp = (int32_t)sc->dec * 240;
    if (sc->pol == 1U) dec_bp = (dec_bp * 68) / 100;
    int32_t end_viab_base = 6900 - dec_bp - (int32_t)sc->dis * 110;
    if (sc->pol == 1U) end_viab_base += 480;
    if (sc->pol == 2U) end_viab_base += 620;
    if (sc->pol == 8U) end_viab_base += 800;

    int32_t fail_bp = 1100 + (int32_t)sc->dec * 170 + (int32_t)sc->dis * 95;
    if (sc->pol == 5U) fail_bp = (fail_bp * 54) / 100;
    if (sc->pol == 8U) fail_bp = (fail_bp * 58) / 100;
    if (fail_bp < 100) fail_bp = 100;

    int32_t dup_bp = 2400 + (int32_t)sc->rule * 220;
    if (sc->pol == 3U) dup_bp += 1400;
    if (sc->pol == 8U) dup_bp += 1200;
    if (dup_bp > 9200) dup_bp = 9200;

    uint32_t step_stride = (pt->count + EP_NUM_STEPS - 1U) / EP_NUM_STEPS;
    uint32_t observed = 0U;

    for (uint32_t k = 0U; k < pt->count; ++k) {
        uint16_t i = pt->src[k];
        uint16_t j = pt->dst[k];
        ep_bitmap_set(bm, i, j);
        observed++;

        const EpEntity *src = &reg->entities[i];
        const EpEntity *dst = &reg->entities[j];
        uint32_t step = k / step_stride;
        uint64_t pseed = sc_seed ^ ((uint64_t)i * 0x9e3779b97f4a7c15ULL) ^
                         ((uint64_t)j * 0xbf58476d1ce4e5b9ULL) ^ (uint64_t)step;

        uint64_t z = pseed + 0x9e3779b97f4a7c15ULL;
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        int32_t noise_u = (int32_t)(z % 13ULL) - 6;

        int32_t offered = (src->accession_offer_u * cap_scale) / 100 + (dst->vault_cap_u >> 2) + noise_u;
        if (offered < 14) offered = 14;

        int32_t lost = (offered * dis_loss_bp) / 10000;
        int32_t avail = offered - lost;

        int32_t eff_viab = (src->viability_bp + dst->viability_bp) >> 1;
        int32_t rej_pct = (eff_viab < req_viab) ? 46 : 9;
        if (sc->pol == 2U) rej_pct = (rej_pct * 78) / 100;
        if (sc->pol == 4U) rej_pct = (rej_pct * 68) / 100;
        if (sc->pol == 5U) rej_pct = (rej_pct * 76) / 100;
        if (sc->pol == 6U) rej_pct = (rej_pct * 64) / 100;
        if (sc->pol == 8U) rej_pct = (rej_pct * 62) / 100;
        int32_t rejected = (avail * rej_pct) / 100;

        int32_t rem = avail - rejected;
        int32_t demand = (dst->exchange_demand_u * dem_mult) / 100 + (src->regen_priority_cls * 3);
        int32_t tx_out = rem < demand ? rem : demand;
        tx_out = (tx_out * pol_boost) / 100;
        if (tx_out > rem) tx_out = rem;

        int32_t transit_lost = (tx_out * tr_loss_bp) / 10000;
        int32_t tx_in = tx_out - transit_lost;

        int32_t after_tx = rem - tx_out;
        int32_t quarantined = (after_tx * quar_bp) / 10000;
        int32_t retained = after_tx - quarantined;

        int32_t end_viab = end_viab_base + (int32_t)src->viability_cls * 160 - retained * 10;
        if (end_viab < 1500) end_viab = 1500;
        if (end_viab > 9800) end_viab = 9800;

        off_sum += offered;
        tx_out_sum += tx_out;
        tx_in_sum += tx_in;
        tr_lost_sum += transit_lost;
        ret_sum += retained;
        rej_sum += rejected;
        lost_sum += lost;
        quar_sum += quarantined;
        viab_sum += end_viab;
        fail_sum += fail_bp;
        dup_sum += dup_bp;

        eco_off[src->ecosystem_id] += offered;
        eco_tx[src->ecosystem_id] += tx_out;
    }

    uint32_t total_bits = 0U;
    for (uint32_t w = 0U; w < EP_BITMAP_WORDS; ++w) {
        total_bits += (uint32_t)ep_popcnt64(bm->bits[w]);
    }
    uint32_t self_cnt = 0U;
    for (uint16_t i = 0; i < EP_NUM_ENTITIES; ++i) {
        if (ep_bitmap_get(bm, i, i)) self_cnt++;
    }
    uint32_t unique_offdiag = total_bits - self_cnt;
    uint32_t miss_cnt = (unique_offdiag < EP_EXPECTED_PAIRS) ? (EP_EXPECTED_PAIRS - unique_offdiag) : 0U;

    out->observed_pairs = observed;
    out->missing_pairs = miss_cnt;
    out->self_pairs = self_cnt;
    out->ledger.offered = off_sum;
    out->ledger.transferred_out = tx_out_sum;
    out->ledger.transferred_in = tx_in_sum;
    out->ledger.transit_lost = tr_lost_sum;
    out->ledger.retained = ret_sum;
    out->ledger.rejected = rej_sum;
    out->ledger.lost = lost_sum;
    out->ledger.quarantined = quar_sum;
    out->unbalanced_ledgers = ep_ledger_balanced(&out->ledger) ? 0U : 1U;

    double denom = (off_sum > 0) ? (double)off_sum : 1.0;
    double npairs = (observed > 0U) ? (double)observed : 1.0;
    double tx_den = (tx_out_sum > 0) ? (double)tx_out_sum : 1.0;
    out->exchange_fulfillment_ratio = (double)tx_out_sum / denom;
    out->viable_end_ratio = (viab_sum / npairs) / 10000.0;
    out->dispatched_fail_ratio = (fail_sum / npairs) / 10000.0;
    out->transit_loss_rate = (double)tr_lost_sum / tx_den;
    out->duplicate_coverage_idx = (dup_sum / npairs) / 10000.0;

    for (uint8_t e = 0U; e < EP_NUM_ECOSYSTEMS; ++e) {
        EpEcoStepAdjust adj;
        ep_eco_eval_step(e, sc->dis, sc->dec, sc->dem, sc->rule, &adj);
        double base_r = (eco_off[e] > 0) ? ((double)eco_tx[e] / (double)eco_off[e]) : 0.0;
        double adj_r = base_r * ((double)adj.eff_viability_bp / 5600.0);
        if (adj_r > 0.99) adj_r = 0.99;
        if (adj_r < 0.15) adj_r = 0.15;
        out->eco_fulfill_bp[e] = (int32_t)(adj_r * 10000.0 + 0.5);
    }

    if (!isfinite(out->exchange_fulfillment_ratio) || !isfinite(out->viable_end_ratio) ||
        !isfinite(out->dispatched_fail_ratio) || !isfinite(out->transit_loss_rate) ||
        !isfinite(out->duplicate_coverage_idx)) {
        out->non_finite = 1U;
    }
    if (out->exchange_fulfillment_ratio < 0.0 || out->exchange_fulfillment_ratio > 1.0) out->oob = 1U;
}

bool ep_test_hole_negative_control(const EpRegistry *reg, const EpPairTable *pt) {
    EpPairTable holed = {pt->src, pt->dst, pt->count - 1U};
    EpPairBitmap *bm = (EpPairBitmap *)malloc(sizeof(EpPairBitmap));
    if (!bm) return false;
    EpScenarioParams sc = {0, 0, 0, 0, 0, 0, 0};
    EpScenarioEval ev;
    ep_run_all_pairs_scenario(reg, &holed, &sc, 0ULL, bm, &ev);
    free(bm);
    return (ev.missing_pairs == 1U && ev.observed_pairs == EP_EXPECTED_PAIRS - 1U);
}

bool ep_test_pair_sensitivity(const EpRegistry *reg, const EpPairTable *pt) {
    EpRegistry mod = *reg;
    mod.entities[1].accession_offer_u += 25;
    mod.entities[1].viability_bp -= 2500;
    EpPairBitmap *bm = (EpPairBitmap *)malloc(sizeof(EpPairBitmap));
    if (!bm) return false;
    EpScenarioParams sc = {1, 1, 1, 1, 1, 1, 0};
    EpScenarioEval ev_orig, ev_mod;
    ep_run_all_pairs_scenario(reg, pt, &sc, 0ULL, bm, &ev_orig);
    ep_run_all_pairs_scenario(&mod, pt, &sc, 0ULL, bm, &ev_mod);
    free(bm);
    return (ev_orig.ledger.offered != ev_mod.ledger.offered ||
            ev_orig.ledger.rejected != ev_mod.ledger.rejected);
}
