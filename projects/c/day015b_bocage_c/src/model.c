#include "model.h"
#include "eco_rules.h"
#include "rng.h"

#include <limits.h>

int64_t bc_add_i64(int64_t a, int64_t b, bool *overflow) {
    if ((b > 0 && a > INT64_MAX - b) || (b < 0 && a < INT64_MIN - b)) {
        if (overflow) *overflow = true;
        return 0;
    }
    return a + b;
}

int64_t bc_mul_div_i64(int64_t a, int64_t b, int64_t denom, bool *overflow) {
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

bool bc_ledger_balanced(const BcLedger *l) {
    return l->offered == (l->served + l->relocated + l->rejected + l->lost + l->stored);
}

BcPairOutcome bc_eval_pair(const BcEntity *src, const BcEntity *dst,
                           const BcScenarioParams *sc, uint64_t pair_seed) {
    BcPairOutcome out = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uint64_t h = bc_splitmix64_next(&pair_seed);
    int32_t noise_u = (int32_t)(h % 13ULL) - 6;
    int32_t noise_bp = (int32_t)((h >> 8) % 501ULL) - 250;

    int32_t cap_scale = 76 + (int32_t)sc->cap * 12;
    int32_t raw_offer = (src->service_offer_u * cap_scale) / 100 + (dst->hive_cap_u / 16) + noise_u;
    if (raw_offer < 12) raw_offer = 12;

    BcEcoRuleEffect eco_eff = bc_eco_apply_rule(dst->eco_id, sc->dis, sc->phen, sc->pol, raw_offer);
    int32_t offered = raw_offer + eco_eff.service_bonus_u;
    if (offered < 8) offered = 8;

    /* Phenology overlap check */
    int32_t phen_bp = 9400 - (int32_t)sc->phen * 750 - eco_eff.bloom_pen_bp;
    int32_t eff_bloom_bp = (dst->bloom_phase_bp + phen_bp) / 2 + noise_bp;

    /* Disruption loss (weather, mites/disease, mortality) */
    int32_t dis_loss_bp = 550 + (int32_t)sc->dis * 170;
    if (sc->pol == 5) dis_loss_bp -= 210;
    if (sc->pol == 6) dis_loss_bp -= 190;
    if (sc->pol == 8) dis_loss_bp -= 240;
    if (dis_loss_bp < 120) dis_loss_bp = 120;
    int32_t lost = (offered * dis_loss_bp) / 10000;
    if (lost > offered) lost = offered;

    int32_t avail = offered - lost;
    int32_t demand = (dst->service_demand_u * (92 + (int32_t)sc->dis * 3)) / 100 +
                     (src->crop_cls * 3) + (int32_t)((h >> 16) % 7ULL);
    if (demand < 4) demand = 4;

    /* Rejection (unbloomed / pesticide zone / lease mismatch) */
    int32_t req_bloom_bp = 3100 + (int32_t)src->crop_cls * 920;
    int32_t rej_pct = 0;
    if (eff_bloom_bp < req_bloom_bp) {
        rej_pct = 55;
        out.reject_reason = 1;
    } else if (src->lease_ask_bp > dst->lease_ask_bp + 1800 + (int32_t)sc->cost * 350) {
        rej_pct = 24;
        out.reject_reason = 2;
    }
    if (rej_pct > 0) {
        if (sc->pol == 2) rej_pct = (rej_pct * 75) / 100;
        if (sc->pol == 3) rej_pct = (rej_pct * 45) / 100;
        if (sc->pol == 8) rej_pct = (rej_pct * 55) / 100;
    }
    int32_t rejected = (avail * rej_pct) / 100;

    int32_t rem = avail - rejected;
    int32_t serve_cap = rem < demand ? rem : demand;
    /* Active service-capacity levers for all policies */
    int32_t pol_boost_pct = 100;
    if (sc->pol == 1) pol_boost_pct = 108;
    else if (sc->pol == 2) pol_boost_pct = 106;
    else if (sc->pol == 3) pol_boost_pct = 105;
    else if (sc->pol == 4) pol_boost_pct = 105;
    else if (sc->pol == 5) pol_boost_pct = 104;
    else if (sc->pol == 6) pol_boost_pct = 104;
    else if (sc->pol == 7) pol_boost_pct = 107;
    else if (sc->pol == 8) pol_boost_pct = 110;
    serve_cap = (serve_cap * pol_boost_pct) / 100;
    if (serve_cap > rem) serve_cap = rem;
    int32_t served = serve_cap;

    int32_t excess = rem - served;
    int32_t reloc_bp = 2300 + eco_eff.reloc_shift_bp;
    if (sc->pol == 4 || sc->pol == 8) reloc_bp += 1900;
    if (reloc_bp < 500) reloc_bp = 500;
    if (reloc_bp > 8500) reloc_bp = 8500;
    int32_t relocated = (excess * reloc_bp) / 10000;
    int32_t stored = excess - relocated;

    int32_t gap_days = 10 + (stored / 2) + (int32_t)sc->phen * 2 + (int32_t)sc->dis;
    if (sc->pol == 1) gap_days = (gap_days * 70) / 100;
    if (sc->pol == 8) gap_days = (gap_days * 74) / 100;
    gap_days = (gap_days * eco_eff.gap_factor_bp) / 10000;
    if (gap_days < 1) gap_days = 1;

    int32_t mort_bp = 420 + (int32_t)sc->dis * 110 + (stored * 12);
    if (sc->pol == 3) mort_bp = (mort_bp * 65) / 100;
    if (sc->pol == 6) mort_bp = (mort_bp * 75) / 100;
    if (sc->pol == 8) mort_bp = (mort_bp * 68) / 100;

    int32_t dens_bp = 1600 + stored * 55 + (int32_t)sc->dis * 130 - (int32_t)sc->cap * 120;
    if (sc->pol == 4) dens_bp = (dens_bp * 68) / 100;
    if (sc->pol == 8) dens_bp = (dens_bp * 72) / 100;
    if (dens_bp < 150) dens_bp = 150;

    out.offered_u = offered;
    out.served_u = served;
    out.relocated_u = relocated;
    out.rejected_u = rejected;
    out.lost_u = lost;
    out.stored_u = stored;
    out.nectar_gap_days = gap_days;
    out.mortality_bp = mort_bp;
    out.excess_density_bp = dens_bp;
    return out;
}

bool bc_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ok) {
    BcEntity a = {0, 0, 0, 0, 0, 80, 60, 8800, 7500, 80, 4500, 1400};
    BcEntity b = {1, 1, 0, 0, 0, 80, 60, 8800, 7500, 80, 4500, 1400};
    BcScenarioParams sc = {0, 0, 0, 1, 1, 0, 0};
    BcPairOutcome r1 = bc_eval_pair(&a, &b, &sc, 12345ULL);
    BcLedger l1 = {r1.offered_u, r1.served_u, r1.relocated_u, r1.rejected_u, r1.lost_u, r1.stored_u};

    /* Negative fixture: late phenology/pesticide buffer rejects unbloomed crop */
    BcEntity c_late = {2, 2, 19, 1, 4, 80, 60, 2100, 6000, 60, 4500, 1500};
    BcEntity b_zone = {3, 3, 19, 1, 4, 80, 60, 2000, 6000, 60, 4500, 1500};
    BcScenarioParams sc_late = {1, 4, 8, 1, 0, 0, 0};
    BcPairOutcome r2 = bc_eval_pair(&c_late, &b_zone, &sc_late, 999ULL);
    BcLedger l2 = {r2.offered_u, r2.served_u, r2.relocated_u, r2.rejected_u, r2.lost_u, r2.stored_u};

    *fixtures_ok = bc_ledger_balanced(&l1) && (r1.served_u > 0);
    *neg_ok = bc_ledger_balanced(&l2) && (r2.rejected_u > 0) && (r2.reject_reason == 1);
    return (*fixtures_ok) && (*neg_ok);
}
