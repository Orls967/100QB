#include "model.h"
#include "eco_rules.h"
#include "rng.h"

#include <limits.h>

int64_t lm_add_i64(int64_t a, int64_t b, bool *overflow) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) {
        if (overflow) *overflow = true;
        return 0;
    }
    return a + b;
}

int64_t lm_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow) {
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

bool lm_ledger_balanced(const LmLedger *l) {
    return l->offered == (l->deployed + l->lent + l->rejected + l->lost + l->stored);
}

LmPairOutcome lm_eval_pair(const LmEntity *src, const LmEntity *dst,
                           const LmScenarioParams *sc, uint64_t pair_seed) {
    LmPairOutcome out = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uint64_t h = lm_splitmix64_next(&pair_seed);
    int32_t noise_u = (int32_t)(h % 13ULL) - 6;
    int32_t noise_bp = (int32_t)((h >> 8) % 501ULL) - 250;

    int32_t cap_scale = 76 + (int32_t)sc->cap * 12;
    int32_t raw_offer = (src->cap_offer_u * cap_scale) / 100 + (dst->tank_cap_u / 16) + noise_u;
    if (raw_offer < 12) raw_offer = 12;

    LmEcoRuleEffect eco_eff = lm_eco_apply_rule(dst->eco_id, sc->dis, sc->fuel, sc->pol, raw_offer);
    int32_t offered = raw_offer + eco_eff.cap_bonus_u;
    if (offered < 8) offered = 8;

    int32_t fuel_bp = 9300 - (int32_t)sc->fuel * 720 - eco_eff.moist_pen_bp;
    int32_t eff_hold_bp = (dst->firebreak_bp + fuel_bp) / 2 + noise_bp;

    /* Fatigue, equipment failure, and weather access loss */
    int32_t dis_loss_bp = 540 + (int32_t)sc->dis * 170;
    if (sc->pol == 4) dis_loss_bp -= 180;
    if (sc->pol == 6) dis_loss_bp -= 210;
    if (sc->pol == 8) dis_loss_bp -= 240;
    if (dis_loss_bp < 120) dis_loss_bp = 120;
    int32_t lost = (offered * dis_loss_bp) / 10000;
    if (lost > offered) lost = offered;

    int32_t avail = offered - lost;
    int32_t demand = (dst->cap_demand_u * (92 + (int32_t)sc->dis * 3)) / 100 +
                     (src->fuel_cls * 3) + (int32_t)((h >> 16) % 7ULL);
    if (demand < 4) demand = 4;

    int32_t req_hold_bp = 3100 + (int32_t)src->fuel_cls * 920;
    int32_t rej_pct = 0;
    if (eff_hold_bp < req_hold_bp) {
        rej_pct = 54;
        out.reject_reason = 1;
    } else if (src->deploy_ask_bp > dst->deploy_ask_bp + 1800 + (int32_t)sc->cost * 350) {
        rej_pct = 24;
        out.reject_reason = 2;
    }
    if (rej_pct > 0) {
        if (sc->pol == 2) rej_pct = (rej_pct * 78) / 100;
        if (sc->pol == 5) rej_pct = (rej_pct * 55) / 100;
        if (sc->pol == 8) rej_pct = (rej_pct * 60) / 100;
    }
    int32_t rejected = (avail * rej_pct) / 100;

    int32_t rem = avail - rejected;
    int32_t serve_cap = rem < demand ? rem : demand;
    int32_t pol_boost = 100;
    if (sc->pol == 1) pol_boost = 107;
    else if (sc->pol == 2) pol_boost = 106;
    else if (sc->pol == 3) pol_boost = 105;
    else if (sc->pol == 4) pol_boost = 104;
    else if (sc->pol == 5) pol_boost = 105;
    else if (sc->pol == 6) pol_boost = 105;
    else if (sc->pol == 7) pol_boost = 108;
    else if (sc->pol == 8) pol_boost = 110;
    serve_cap = (serve_cap * pol_boost) / 100;
    if (serve_cap > rem) serve_cap = rem;
    int32_t deployed = serve_cap;

    int32_t excess = rem - deployed;
    int32_t lend_bp = 2300 + eco_eff.lend_shift_bp;
    if (sc->pol == 3 || sc->pol == 8) lend_bp += 1900;
    if (lend_bp < 500) lend_bp = 500;
    if (lend_bp > 8500) lend_bp = 8500;
    int32_t lent = (excess * lend_bp) / 10000;
    int32_t stored = excess - lent;

    int32_t burn_bp = 1400 + (stored * 50) + (int32_t)sc->dis * 140 + (int32_t)sc->fuel * 110;
    if (sc->pol == 1) burn_bp = (burn_bp * 70) / 100;
    if (sc->pol == 8) burn_bp = (burn_bp * 75) / 100;
    burn_bp = (burn_bp * eco_eff.burn_factor_bp) / 10000;
    if (burn_bp < 150) burn_bp = 150;
    if (burn_bp > 9600) burn_bp = 9600;

    int32_t resp_m = 22 + (stored * 2) + (int32_t)sc->dis * 3 + (int32_t)sc->fuel * 2;
    if (sc->pol == 3) resp_m = (resp_m * 72) / 100;
    if (sc->pol == 8) resp_m = (resp_m * 75) / 100;
    if (resp_m < 4) resp_m = 4;

    int32_t fat_bp = 480 + (int32_t)sc->dis * 100 + stored * 14;
    if (sc->pol == 6) fat_bp = (fat_bp * 68) / 100;
    if (sc->pol == 8) fat_bp = (fat_bp * 70) / 100;

    out.offered_u = offered;
    out.deployed_u = deployed;
    out.lent_u = lent;
    out.rejected_u = rejected;
    out.lost_u = lost;
    out.stored_u = stored;
    out.burn_area_bp = burn_bp;
    out.response_min = resp_m;
    out.fatigue_loss_bp = fat_bp;
    return out;
}

bool lm_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok) {
    LmEntity a = {0, 0, 0, 0, 0, 80, 60, 8800, 7500, 80, 4500, 1400};
    LmEntity b = {1, 1, 0, 0, 0, 80, 60, 8800, 7500, 80, 4500, 1400};
    LmScenarioParams sc = {0, 0, 0, 1, 1, 0, 0};
    LmPairOutcome r1 = lm_eval_pair(&a, &b, &sc, 12345ULL);
    LmLedger l1 = {r1.offered_u, r1.deployed_u, r1.lent_u, r1.rejected_u, r1.lost_u, r1.stored_u};

    LmEntity c_haz = {2, 2, 8, 1, 4, 80, 60, 2100, 6000, 60, 4500, 1500};
    LmEntity b_haz = {3, 3, 8, 1, 4, 80, 60, 2000, 6000, 60, 4500, 1500};
    LmScenarioParams sc_haz = {1, 4, 8, 1, 0, 0, 0};
    LmPairOutcome r2 = lm_eval_pair(&c_haz, &b_haz, &sc_haz, 999ULL);
    LmLedger l2 = {r2.offered_u, r2.deployed_u, r2.lent_u, r2.rejected_u, r2.lost_u, r2.stored_u};

    *fixtures_ok = lm_ledger_balanced(&l1) && (r1.deployed_u > 0);
    *neg_ok = lm_ledger_balanced(&l2) && (r2.rejected_u > 0) && (r2.reject_reason == 1);
    return (*fixtures_ok) && (*neg_ok);
}
