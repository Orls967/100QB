#include "model.h"
#include "eco_rules.h"
#include <limits.h>
#include <stddef.h>

int64_t ep_add_i64(int64_t a, int64_t b, bool *overflow) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) {
        if (overflow) *overflow = true;
        return 0;
    }
    return a + b;
}

int64_t ep_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow) {
    if (denom == 0) {
        if (overflow) *overflow = true;
        return 0;
    }
    __int128 prod = (__int128)a * (__int128)b;
    __int128 q = prod / (__int128)denom;
    if (q > INT64_MAX || q < INT64_MIN) {
        if (overflow) *overflow = true;
        return 0;
    }
    return (int64_t)q;
}

bool ep_ledger_balanced(const EpLedger *l) {
    if (l->offered < 0 || l->transferred_out < 0 || l->transferred_in < 0 ||
        l->transit_lost < 0 || l->retained < 0 || l->rejected < 0 ||
        l->lost < 0 || l->quarantined < 0) {
        return false;
    }
    bool origin_ok = (l->offered == (l->transferred_out + l->retained +
                                      l->rejected + l->lost + l->quarantined));
    bool transfer_ok = (l->transferred_out == (l->transferred_in + l->transit_lost));
    return origin_ok && transfer_ok;
}

bool ep_ledger_add(EpLedger *acc, const EpLedger *delta, bool *overflow) {
    if (!acc || !delta) return false;
    acc->offered = ep_add_i64(acc->offered, delta->offered, overflow);
    acc->transferred_out = ep_add_i64(acc->transferred_out, delta->transferred_out, overflow);
    acc->transferred_in = ep_add_i64(acc->transferred_in, delta->transferred_in, overflow);
    acc->transit_lost = ep_add_i64(acc->transit_lost, delta->transit_lost, overflow);
    acc->retained = ep_add_i64(acc->retained, delta->retained, overflow);
    acc->rejected = ep_add_i64(acc->rejected, delta->rejected, overflow);
    acc->lost = ep_add_i64(acc->lost, delta->lost, overflow);
    acc->quarantined = ep_add_i64(acc->quarantined, delta->quarantined, overflow);
    return !(*overflow) && ep_ledger_balanced(acc);
}

void ep_lot_step_viability(EpAccessionLot *lot, int32_t decay_bp, int32_t regen_thresh_bp,
                           int32_t regen_boost_bp, bool allow_regen) {
    if (!lot || !lot->active) return;
    lot->age_steps++;
    lot->viability_bp -= decay_bp;
    if (lot->viability_bp < 0) lot->viability_bp = 0;
    if (allow_regen && lot->viability_bp <= regen_thresh_bp) {
        lot->viability_bp += regen_boost_bp;
        if (lot->viability_bp > 9800) lot->viability_bp = 9800;
        lot->regen_count++;
    }
}

EpPairOutcome ep_eval_pair(const EpEntity *src, const EpEntity *dst,
                           const EpScenarioParams *sc, uint64_t pair_seed) {
    EpPairOutcome out = {0};

    uint64_t z = pair_seed + 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    int32_t noise_u = (int32_t)(z % 13ULL) - 6;

    int32_t cap_scale = 76 + (int32_t)sc->cap * 12;
    int32_t offered = (src->accession_offer_u * cap_scale) / 100 + (dst->vault_cap_u >> 2) + noise_u;
    if (offered < 14) offered = 14;

    int32_t dis_loss_bp = 420 + (int32_t)sc->dis * 140 + (int32_t)sc->dec * 55;
    if (sc->pol == 3U) dis_loss_bp -= 140;
    if (sc->pol == 7U) dis_loss_bp -= 210;
    if (sc->pol == 8U) dis_loss_bp -= 230;
    if (dis_loss_bp < 90) dis_loss_bp = 90;

    int32_t lost = (offered * dis_loss_bp) / 10000;
    int32_t avail = offered - lost;

    int32_t eff_viab = (src->viability_bp + dst->viability_bp) >> 1;
    int32_t req_viab = 4100 + (int32_t)sc->rule * 310 + (int32_t)sc->dec * 140;
    int32_t rej_pct = (eff_viab < req_viab) ? 46 : 9;
    if (sc->pol == 2U) rej_pct = (rej_pct * 78) / 100;
    if (sc->pol == 4U) rej_pct = (rej_pct * 68) / 100;
    if (sc->pol == 5U) rej_pct = (rej_pct * 76) / 100;
    if (sc->pol == 6U) rej_pct = (rej_pct * 64) / 100;
    if (sc->pol == 8U) rej_pct = (rej_pct * 62) / 100;
    int32_t rejected = (avail * rej_pct) / 100;
    if (rejected > avail) rejected = avail;

    int32_t rem = avail - rejected;
    int32_t demand = (dst->exchange_demand_u * (88 + (int32_t)sc->dem * 6)) / 100 + (src->regen_priority_cls * 3);
    int32_t pol_boost = 100;
    if (sc->pol == 1U) pol_boost = 104;
    else if (sc->pol == 2U) pol_boost = 105;
    else if (sc->pol == 3U) pol_boost = 105;
    else if (sc->pol == 4U) pol_boost = 110;
    else if (sc->pol == 5U) pol_boost = 104;
    else if (sc->pol == 6U) pol_boost = 107;
    else if (sc->pol == 7U) pol_boost = 106;
    else if (sc->pol == 8U) pol_boost = 112;

    int32_t tx_out = rem < demand ? rem : demand;
    tx_out = (tx_out * pol_boost) / 100;
    if (tx_out > rem) tx_out = rem;

    int32_t tr_loss_bp = 180 + (int32_t)sc->dis * 35;
    if (sc->pol == 7U) tr_loss_bp = (tr_loss_bp * 65) / 100;
    if (sc->pol == 8U) tr_loss_bp = (tr_loss_bp * 60) / 100;
    int32_t transit_lost = (tx_out * tr_loss_bp) / 10000;
    int32_t tx_in = tx_out - transit_lost;

    int32_t after_tx = rem - tx_out;
    int32_t quar_bp = 1800 + (int32_t)sc->rule * 180;
    if (sc->pol == 5U) quar_bp += 600;
    if (quar_bp > 7500) quar_bp = 7500;
    int32_t quarantined = (after_tx * quar_bp) / 10000;
    int32_t retained = after_tx - quarantined;

    int32_t dec_bp = (int32_t)sc->dec * 240;
    if (sc->pol == 1U) dec_bp = (dec_bp * 68) / 100;
    int32_t end_viab_bp = 6900 - dec_bp - (int32_t)sc->dis * 110 + (int32_t)src->viability_cls * 160 - retained * 10;
    if (sc->pol == 1U) end_viab_bp += 480;
    if (sc->pol == 2U) end_viab_bp += 620;
    if (sc->pol == 8U) end_viab_bp += 800;
    if (end_viab_bp < 1500) end_viab_bp = 1500;
    if (end_viab_bp > 9800) end_viab_bp = 9800;

    int32_t fail_bp = 1100 + (int32_t)sc->dec * 170 + (int32_t)sc->dis * 95;
    if (sc->pol == 5U) fail_bp = (fail_bp * 54) / 100;
    if (sc->pol == 8U) fail_bp = (fail_bp * 58) / 100;
    if (fail_bp < 100) fail_bp = 100;

    int32_t dup_bp = 2400 + (int32_t)sc->rule * 220;
    if (sc->pol == 3U) dup_bp += 1400;
    if (sc->pol == 8U) dup_bp += 1200;
    if (dup_bp > 9200) dup_bp = 9200;

    out.offered_u = offered;
    out.transferred_out_u = tx_out;
    out.transferred_in_u = tx_in;
    out.transit_lost_u = transit_lost;
    out.retained_u = retained;
    out.rejected_u = rejected;
    out.lost_u = lost;
    out.quarantined_u = quarantined;
    out.viable_end_bp = end_viab_bp;
    out.dispatched_fail_bp = fail_bp;
    out.dup_backup_bp = dup_bp;
    out.reject_reason = (rejected > 0) ? (uint8_t)(1U + (eff_viab < req_viab ? 1U : 0U)) : 0U;
    return out;
}

bool ep_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok) {
    bool ov = false;
    int64_t s = ep_add_i64(1400, 260, &ov);
    int64_t q = ep_mul_div_i64(1000, 1800, 10000, &ov);
    bool arith_ok = (!ov && s == 1660 && q == 180);

    EpEntity src = {0, 0, 0, 4, 4, 0, 100, 80, 24, 7200, "ENT_0000"};
    EpEntity dst = {1, 1, 1, 3, 3, 0, 90, 90, 20, 6800, "ENT_0001"};
    EpScenarioParams sc = {0, 0, 0, 2, 1, 0, 0};

    EpPairOutcome ok_o = ep_eval_pair(&src, &dst, &sc, 0x54321ULL);
    EpLedger lg = {ok_o.offered_u, ok_o.transferred_out_u, ok_o.transferred_in_u,
                   ok_o.transit_lost_u, ok_o.retained_u, ok_o.rejected_u,
                   ok_o.lost_u, ok_o.quarantined_u};
    bool leg_ok = ep_ledger_balanced(&lg);

    /* Negative fixture: low viability triggers elevated rejection. */
    EpEntity low_src = src;
    low_src.viability_bp = 2100;
    EpEntity low_dst = dst;
    low_dst.viability_bp = 2300;
    EpPairOutcome rej_o = ep_eval_pair(&low_src, &low_dst, &sc, 0x54321ULL);
    bool rej_neg_ok = (rej_o.rejected_u > ok_o.rejected_u && rej_o.reject_reason == 2U);

    /* Negative fixture: unbalanced origin or transfer ledger must fail. */
    EpLedger bad_lg1 = lg;
    bad_lg1.retained += 1;
    EpLedger bad_lg2 = lg;
    bad_lg2.transferred_in += 1;
    bool bad_lg_ok = (!ep_ledger_balanced(&bad_lg1) && !ep_ledger_balanced(&bad_lg2));

    /* In-place lot viability & periodic regeneration fixture. */
    EpAccessionLot lot = {101, 6100, 0U, 0U, true};
    ep_lot_step_viability(&lot, 350, 5800, 1400, true);
    bool lot_ok = (lot.viability_bp == 7150 && lot.regen_count == 1U && lot.age_steps == 1U);

    /* Overflow negative check. */
    bool ov2 = false;
    (void)ep_add_i64(INT64_MAX, 5, &ov2);

    /* Multi-ecosystem rule check across all 30 ecosystems. */
    bool eco30_ok = true;
    for (uint8_t e = 0U; e < EP_NUM_ECOSYSTEMS; ++e) {
        EpEcoStepAdjust adj;
        ep_eco_eval_step(e, 1U, 2U, 2U, 1U, &adj);
        if (adj.eff_viability_bp <= 0 || adj.regen_interval_steps < 10U) {
            eco30_ok = false;
        }
    }

    *fixtures_ok = (arith_ok && leg_ok && lot_ok && eco30_ok);
    *neg_ok = (rej_neg_ok && bad_lg_ok && ov2);
    return (*fixtures_ok && *neg_ok);
}
