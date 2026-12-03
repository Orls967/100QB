#include "model.h"
#include "eco_rules.h"
#include <limits.h>
#include <stddef.h>

int64_t tr_add_i64(int64_t a, int64_t b, bool *overflow) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) {
        if (overflow) *overflow = true;
        return 0;
    }
    return a + b;
}

int64_t tr_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow) {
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

bool tr_ledger_balanced(const TrLedger *l) {
    if (l->offered < 0 || l->issued < 0 || l->buffered < 0 ||
        l->rejected < 0 || l->reversed < 0 || l->stored < 0) {
        return false;
    }
    return l->offered == (l->issued + l->buffered + l->rejected + l->reversed + l->stored);
}

bool tr_ledger_add(TrLedger *acc, const TrLedger *delta, bool *overflow) {
    if (!acc || !delta) return false;
    acc->offered = tr_add_i64(acc->offered, delta->offered, overflow);
    acc->issued = tr_add_i64(acc->issued, delta->issued, overflow);
    acc->buffered = tr_add_i64(acc->buffered, delta->buffered, overflow);
    acc->rejected = tr_add_i64(acc->rejected, delta->rejected, overflow);
    acc->reversed = tr_add_i64(acc->reversed, delta->reversed, overflow);
    acc->stored = tr_add_i64(acc->stored, delta->stored, overflow);
    return !(*overflow) && tr_ledger_balanced(acc);
}

void tr_buffer_pool_init(TrBufferPoolState *bp, int64_t initial_u) {
    bp->pool_balance_u = (initial_u > 0) ? initial_u : 0;
    bp->total_contributions_u = bp->pool_balance_u;
    bp->total_claims_u = 0;
    bp->uncovered_claims_u = 0;
    bp->insolvent_events = 0U;
}

int64_t tr_buffer_pool_step(TrBufferPoolState *bp, int64_t contrib_u, int64_t reversal_claim_u) {
    bool ov = false;
    if (contrib_u > 0) {
        bp->pool_balance_u = tr_add_i64(bp->pool_balance_u, contrib_u, &ov);
        bp->total_contributions_u = tr_add_i64(bp->total_contributions_u, contrib_u, &ov);
    }
    int64_t covered = 0;
    if (reversal_claim_u > 0) {
        bp->total_claims_u = tr_add_i64(bp->total_claims_u, reversal_claim_u, &ov);
        if (bp->pool_balance_u >= reversal_claim_u) {
            covered = reversal_claim_u;
            bp->pool_balance_u -= reversal_claim_u;
        } else {
            covered = bp->pool_balance_u;
            int64_t uncov = reversal_claim_u - covered;
            bp->uncovered_claims_u = tr_add_i64(bp->uncovered_claims_u, uncov, &ov);
            bp->pool_balance_u = 0;
            bp->insolvent_events++;
        }
    }
    return covered;
}

bool tr_vintage_cohort_settle(TrVintageCohort *vc, int32_t reversal_u, TrBufferPoolState *bp) {
    if (!vc || !bp || reversal_u < 0) return false;
    vc->reversed_u += reversal_u;
    int64_t cov = tr_buffer_pool_step(bp, (int64_t)vc->buffered_u, (int64_t)reversal_u);
    vc->buffered_u = 0;
    return cov >= 0;
}

TrPairOutcome tr_eval_pair(const TrEntity *src, const TrEntity *dst,
                           const TrScenarioParams *sc, uint64_t pair_seed) {
    TrPairOutcome out = {0};

    uint64_t z = pair_seed + 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    int32_t noise_u = (int32_t)(z % 13ULL) - 6;

    int32_t cap_scale = 76 + (int32_t)sc->cap * 12;
    int32_t offered = (src->carbon_offer_u * cap_scale) / 100 + (dst->buffer_cap_u >> 2) + noise_u;
    if (offered < 14) offered = 14;

    int32_t dis_loss_bp = 480 + (int32_t)sc->dis * 150 + (int32_t)sc->rev * 70;
    if (sc->pol == 2U) dis_loss_bp -= 160;
    if (sc->pol == 3U) dis_loss_bp -= 190;
    if (sc->pol == 5U) dis_loss_bp -= 170;
    if (sc->pol == 7U) dis_loss_bp -= 150;
    if (sc->pol == 8U) dis_loss_bp -= 230;
    if (dis_loss_bp < 110) dis_loss_bp = 110;

    int32_t reversed = (offered * dis_loss_bp) / 10000;
    int32_t avail = offered - reversed;

    int32_t eff_integ = (src->integrity_bp + dst->integrity_bp) >> 1;
    int32_t req_integ = 3800 + (int32_t)sc->rule * 340 + (int32_t)sc->rev * 120;
    int32_t rej_pct = (eff_integ < req_integ) ? 48 : 8;
    if (sc->pol == 4U) rej_pct = (rej_pct * 72) / 100;
    if (sc->pol == 6U) rej_pct = (rej_pct * 74) / 100;
    if (sc->pol == 8U) rej_pct = (rej_pct * 65) / 100;
    int32_t rejected = (avail * rej_pct) / 100;
    if (rejected > avail) rejected = avail;

    int32_t rem = avail - rejected;
    int32_t demand = (dst->credit_demand_u * (90 + (int32_t)sc->price_reg * 5)) / 100 + (src->additionality_cls * 3);
    int32_t pol_boost = 100;
    if (sc->pol == 1U) pol_boost = 103;
    else if (sc->pol == 2U) pol_boost = 106;
    else if (sc->pol == 3U) pol_boost = 105;
    else if (sc->pol == 4U) pol_boost = 104;
    else if (sc->pol == 5U) pol_boost = 105;
    else if (sc->pol == 6U) pol_boost = 107;
    else if (sc->pol == 7U) pol_boost = 108;
    else if (sc->pol == 8U) pol_boost = 111;

    int32_t issued = rem < demand ? rem : demand;
    issued = (issued * pol_boost) / 100;
    if (issued > rem) issued = rem;

    int32_t after_issue = rem - issued;
    int32_t buf_bp = 2200 + (int32_t)sc->rule * 200;
    if (sc->pol == 1U) buf_bp += 1400;
    if (sc->pol == 8U) buf_bp += 1200;
    if (buf_bp > 8500) buf_bp = 8500;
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

    out.offered_u = offered;
    out.issued_u = issued;
    out.buffered_u = buffered;
    out.rejected_u = rejected;
    out.reversed_u = reversed;
    out.stored_u = stored;
    out.uncovered_rev_bp = uncov_bp;
    out.problem_cred_bp = prob_bp;
    out.illegal_log_bp = log_bp;
    out.credit_price_cents = price_c;
    out.reject_reason = (rejected > 0) ? (uint8_t)(1U + (eff_integ < req_integ ? 1U : 0U)) : 0U;
    return out;
}

bool tr_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok) {
    bool ov = false;
    int64_t s = tr_add_i64(1200, 340, &ov);
    int64_t q = tr_mul_div_i64(1000, 2500, 10000, &ov);
    bool arith_ok = (!ov && s == 1540 && q == 250);

    TrEntity src = {0, 0, 0, 4, 4, 0, 100, 80, 24, 6500, "ENT_0000"};
    TrEntity dst = {1, 1, 1, 3, 3, 0, 90, 90, 20, 6200, "ENT_0001"};
    TrScenarioParams sc = {0, 0, 0, 2, 1, 0, 0};

    TrPairOutcome ok_o = tr_eval_pair(&src, &dst, &sc, 0x12345ULL);
    TrLedger lg = {ok_o.offered_u, ok_o.issued_u, ok_o.buffered_u,
                   ok_o.rejected_u, ok_o.reversed_u, ok_o.stored_u};
    bool leg_ok = tr_ledger_balanced(&lg);

    /* Negative fixture: low integrity triggers elevated rejection. */
    TrEntity low_src = src;
    low_src.integrity_bp = 2200;
    TrEntity low_dst = dst;
    low_dst.integrity_bp = 2400;
    TrPairOutcome rej_o = tr_eval_pair(&low_src, &low_dst, &sc, 0x12345ULL);
    bool rej_neg_ok = (rej_o.rejected_u > ok_o.rejected_u && rej_o.reject_reason == 2U);

    /* Negative fixture: unbalanced ledger must fail tr_ledger_balanced. */
    TrLedger bad_lg = lg;
    bad_lg.stored += 1;
    bool bad_lg_ok = !tr_ledger_balanced(&bad_lg);

    /* Buffer pool & vintage cohort fixture. */
    TrBufferPoolState bp;
    tr_buffer_pool_init(&bp, 500);
    TrVintageCohort vc = {2026U, 400, 100, 0, 3U};
    bool vc_ok = tr_vintage_cohort_settle(&vc, 250, &bp);
    bool bp_ok = (vc_ok && bp.pool_balance_u == 350 && bp.uncovered_claims_u == 0);

    /* Negative fixture: overflow protection on INT64_MAX. */
    bool ov2 = false;
    (void)tr_add_i64(INT64_MAX, 10, &ov2);

    /* Multi-ecosystem rule check across all 30 ecosystems. */
    bool eco30_ok = true;
    for (uint8_t e = 0U; e < TR_NUM_ECOSYSTEMS; ++e) {
        TrEcoStepAdjust adj;
        tr_eco_eval_step(e, 2U, 3U, 2U, 1U, &adj);
        if (adj.eff_integrity_bp <= 0 || adj.permanence_horizon_yr < 20U) {
            eco30_ok = false;
        }
    }

    *fixtures_ok = (arith_ok && leg_ok && bp_ok && eco30_ok);
    *neg_ok = (rej_neg_ok && bad_lg_ok && ov2);
    return (*fixtures_ok && *neg_ok);
}
