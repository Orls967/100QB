#include "model.h"
#include "eco_rules.h"
#include "rng.h"

#include <limits.h>

int64_t hs_add_i64(int64_t a, int64_t b, bool *overflow) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) {
        if (overflow) *overflow = true;
        return 0;
    }
    return a + b;
}

int64_t hs_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow) {
    if (denom == 0) {
        if (overflow) *overflow = true;
        return 0;
    }
    if (a != 0 && (b > INT64_MAX / (a > 0 ? a : -a) || b < INT64_MIN / (a > 0 ? a : -a))) {
        if (overflow) *overflow = true;
        return 0;
    }
    return (a * b) / denom;
}

bool hs_ledger_balanced(const HsLedger *l) {
    return l->offered == (l->used + l->diverted + l->rejected + l->lost + l->queued);
}

HsPairOutcome hs_eval_pair(const HsEntity *src, const HsEntity *dst,
                           const HsScenarioParams *sc, uint64_t pair_seed) {
    HsPairOutcome out = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uint64_t h = hs_splitmix64_next(&pair_seed);
    int32_t noise_u = (int32_t)(h % 13ULL) - 6;
    int32_t noise_bp = (int32_t)((h >> 8) % 501ULL) - 250;

    int32_t cap_scale = 78 + (int32_t)sc->cap * 12;
    int32_t raw_offer = (src->berth_offer_u * cap_scale) / 100 + (dst->tug_cap_u / 16) + noise_u;
    if (raw_offer < 12) raw_offer = 12;

    HsEcoRuleEffect eco_eff = hs_eco_apply_rule(dst->eco_id, sc->dis, sc->tide, sc->pol, raw_offer);
    int32_t offered = raw_offer + eco_eff.slot_bonus_u;
    if (offered < 8) offered = 8;

    /* Channel depth / tide regime check */
    int32_t tide_depth_bp = 9600 - (int32_t)sc->tide * 825 - eco_eff.draft_pen_bp;
    int32_t eff_depth_bp = (dst->channel_depth_bp + tide_depth_bp) / 2 + noise_bp;

    /* Disruption loss (weather closure, maintenance, inspection) */
    int32_t dis_loss_bp = 400 + (int32_t)sc->dis * 180;
    if (sc->pol == 5 || sc->pol == 8) dis_loss_bp -= 160;
    if (dis_loss_bp < 150) dis_loss_bp = 150;
    int32_t lost = (offered * dis_loss_bp) / 10000;
    if (lost > offered) lost = offered;

    int32_t avail = offered - lost;
    int32_t demand = (dst->berth_demand_u * (92 + (int32_t)sc->dis * 3)) / 100 +
                     (src->vessel_cls * 3) + (int32_t)((h >> 16) % 7ULL);
    if (demand < 4) demand = 4;

    int32_t rejected = 0;
    int32_t diverted = 0;
    int32_t used = 0;
    int32_t queued = 0;

    /* Draft / compatibility rejection */
    int32_t req_draft_bp = 3200 + (int32_t)src->vessel_cls * 950;
    if (eff_depth_bp < req_draft_bp) {
        rejected = (avail * 65) / 100;
        out.reject_reason = 1;
    } else if (src->tariff_ask_bp > dst->tariff_ask_bp + 2400 + (int32_t)sc->cost * 400) {
        rejected = (avail * 25) / 100;
        out.reject_reason = 2;
    }

    int32_t rem = avail - rejected;
    int32_t serve_cap = rem < demand ? rem : demand;
    if (sc->pol == 1 || sc->pol == 7 || sc->pol == 8) {
        serve_cap = (serve_cap * 106) / 100;
        if (serve_cap > rem) serve_cap = rem;
    }
    used = serve_cap;

    int32_t excess = rem - used;
    if (excess > 0) {
        int32_t div_bp = 2200 + eco_eff.divert_shift_bp;
        if (sc->pol == 4 || sc->pol == 8) div_bp += 1800;
        if (div_bp < 500) div_bp = 500;
        if (div_bp > 8500) div_bp = 8500;
        diverted = (excess * div_bp) / 10000;
        queued = excess - diverted;
    }

    /* Wait time, anchorage bunching, and demurrage */
    int32_t base_wait = 18 + (queued * 3) + ((int32_t)sc->dis * 4) + ((int32_t)sc->tide * 2);
    if (sc->pol == 1) base_wait = (base_wait * 78) / 100;
    if (sc->pol == 3) base_wait = (base_wait * (96 - (int32_t)sc->prio * 4)) / 100;
    if (sc->pol == 6) base_wait = (base_wait * 74) / 100;
    if (sc->pol == 8) base_wait = (base_wait * 70) / 100;
    base_wait = (base_wait * eco_eff.wait_factor_bp) / 10000;
    if (base_wait < 2) base_wait = 2;

    int32_t bunch_bp = 1800 + queued * 65 + (int32_t)sc->dis * 190 - (int32_t)sc->cap * 140;
    if (sc->pol == 6 || sc->pol == 8) bunch_bp = (bunch_bp * 68) / 100;
    if (sc->pol == 2) bunch_bp = (bunch_bp * 82) / 100;
    if (bunch_bp < 200) bunch_bp = 200;
    if (bunch_bp > 9800) bunch_bp = 9800;

    int32_t dem_bp = (base_wait * dst->demurrage_bp) / 40 + (sc->cost * 120);

    out.offered_u = offered;
    out.used_u = used;
    out.diverted_u = diverted;
    out.rejected_u = rejected;
    out.lost_u = lost;
    out.queued_u = queued;
    out.wait_min = base_wait;
    out.bunch_bp = bunch_bp;
    out.demurrage_bp = dem_bp;
    return out;
}

bool hs_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok) {
    HsEntity a = {0, 0, 0, 0, 0, 80, 60, 8800, 7500, 80, 5000, 1400};
    HsEntity b = {1, 1, 0, 0, 0, 80, 60, 8800, 7500, 80, 5000, 1400};
    HsScenarioParams sc = {0, 0, 0, 1, 1, 0, 0};
    HsPairOutcome r1 = hs_eval_pair(&a, &b, &sc, 12345ULL);
    HsLedger l1 = {r1.offered_u, r1.used_u, r1.diverted_u, r1.rejected_u, r1.lost_u, r1.queued_u};

    /* Negative fixture: shallow channel rejects high-draft vessel */
    HsEntity deep_v = {2, 2, 6, 1, 4, 80, 60, 2200, 6000, 60, 5000, 1500};
    HsEntity shallow_p = {3, 3, 6, 1, 4, 80, 60, 2000, 6000, 60, 5000, 1500};
    HsScenarioParams sc_silt = {1, 5, 8, 1, 0, 0, 0};
    HsPairOutcome r2 = hs_eval_pair(&deep_v, &shallow_p, &sc_silt, 999ULL);
    HsLedger l2 = {r2.offered_u, r2.used_u, r2.diverted_u, r2.rejected_u, r2.lost_u, r2.queued_u};

    *fixtures_ok = hs_ledger_balanced(&l1) && (r1.used_u > 0);
    *neg_ok = hs_ledger_balanced(&l2) && (r2.rejected_u > 0) && (r2.reject_reason == 1);
    return (*fixtures_ok) && (*neg_ok);
}
