#include "model.h"
#include "eco_rules.h"
#include "rng.h"

void gs_ledger_add(GsHousingLedger *dst, const GsHousingLedger *src, bool *overflow) {
    dst->units_offered = gs_add_i64(dst->units_offered, src->units_offered, overflow);
    dst->units_occupied = gs_add_i64(dst->units_occupied, src->units_occupied, overflow);
    dst->units_sublet = gs_add_i64(dst->units_sublet, src->units_sublet, overflow);
    dst->units_rejected = gs_add_i64(dst->units_rejected, src->units_rejected, overflow);
    dst->units_lost = gs_add_i64(dst->units_lost, src->units_lost, overflow);
    dst->units_stored = gs_add_i64(dst->units_stored, src->units_stored, overflow);
}

bool gs_ledger_is_balanced(const GsHousingLedger *l) {
    if (l->units_offered < 0 || l->units_occupied < 0 || l->units_sublet < 0 ||
        l->units_rejected < 0 || l->units_lost < 0 || l->units_stored < 0) {
        return false;
    }
    bool ov = false;
    int64_t sum = gs_add_i64(l->units_occupied, l->units_sublet, &ov);
    sum = gs_add_i64(sum, l->units_rejected, &ov);
    sum = gs_add_i64(sum, l->units_lost, &ov);
    sum = gs_add_i64(sum, l->units_stored, &ov);
    return !ov && (sum == l->units_offered);
}

GsPairEvalResult gs_evaluate_housing_transfer(const GsEntity *src, const GsEntity *dst,
                                              uint8_t dis_id, uint8_t hab_id, uint8_t cost_id,
                                              uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                              uint64_t pair_noise) {
    GsPairEvalResult res = {0};
    bool ov = false;

    const GsEcosystemDef *seco = &k_ecosystems[src->eco_id];
    const GsEcosystemDef *deco = &k_ecosystems[dst->eco_id];
    const GsDisruptionDef *dis = &k_disruptions[dis_id];
    const GsHabDef *hab = &k_habs[hab_id];
    const GsCostDef *cost = &k_costs[cost_id];
    const GsCapacityDef *cap = &k_capacities[cap_id];
    const GsContractDef *con = &k_contracts[con_id];
    const GsPolicyDef *pol = &k_policies[pol_id];

    int32_t noise_off = (int32_t)(((pair_noise & 255ULL) * 21ULL) >> 8) - 10;
    int32_t noise_hab = (int32_t)((((pair_noise >> 8) & 1023ULL) * 401ULL) >> 10) - 200;
    int32_t noise_arr = (int32_t)((((pair_noise >> 18) & 1023ULL) * 301ULL) >> 10) - 150;

    int64_t base_off = ((int64_t)src->unit_offer_u + (int64_t)dst->unit_demand_u) / 2 + noise_off;
    if (base_off < 0) base_off = 0;
    int64_t offered = gs_mul_div_i64(base_off, dis->offer_mult_bp, 10000, &ov);
    if (offered <= 0) return res;

    uint8_t dist_match = (src->district_id == dst->district_id) ? 1 : 0;
    int32_t hab_eff = (src->hab_quality_bp + hab->hab_bp) / 2 + pol->hab_boost_bp - dis->hab_pen_bp + noise_hab;
    int32_t sanit_eff = (src->sanit_bp + hab->sanit_bp) / 2 + (pol->hab_boost_bp / 2) - (dis->hab_pen_bp / 2);
    GsEcoRuleOutcome er = gs_eval_eco_domain_rule(
        dst->eco_id, src->unit_size_cls, dist_match, hab_eff, sanit_eff, pol_id);

    hab_eff = (int32_t)gs_clamp_i64(hab_eff + er.hab_bonus_bp, 0, 10000);

    /* 1. Independent loss: structural decay/renovation + vacancy/demolition */
    int32_t decay_bp = (int32_t)gs_clamp_i64(seco->decay_bp + er.decay_delta_bp + dis->damage_add_bp - pol->decay_red_bp, 20, 3500);
    int32_t void_bp = (int32_t)gs_clamp_i64(deco->void_bp + er.void_delta_bp, 10, 3000);
    int64_t lost_decay = gs_mul_div_i64(offered, decay_bp, 10000, &ov);
    int64_t lost_void = gs_mul_div_i64(offered, void_bp, 10000, &ov);
    int64_t units_lost = lost_decay + lost_void;
    if (units_lost > offered) units_lost = offered;
    int64_t avail = offered - units_lost;

    /* 2. Independent rejection: habitability deficit + permit/household mismatch */
    int32_t hab_def = deco->hab_req_bp - hab_eff;
    int32_t hab_rej_bp = (hab_def > 0) ? (hab_def * 65) / 100 : 0;
    if (src->unit_size_cls != dst->unit_size_cls && ((src->unit_size_cls + dst->unit_size_cls) % 3 == 0)) hab_rej_bp += 300;
    hab_rej_bp = (int32_t)gs_clamp_i64(hab_rej_bp, 0, 7500);

    int32_t permit_rej_bp = dist_match ? 60 : (con->permit_strict_bp * 35) / 100;
    if (pol_id == 4) permit_rej_bp -= 350; /* PermitFastTrack eases permit friction */
    permit_rej_bp = (int32_t)gs_clamp_i64(permit_rej_bp, 0, 5000);

    int64_t rej_hab = gs_mul_div_i64(avail, hab_rej_bp, 10000, &ov);
    int64_t rej_perm = gs_mul_div_i64(avail, permit_rej_bp, 10000, &ov);
    int64_t units_rejected = rej_hab + rej_perm;
    if (units_rejected > avail) {
        if (units_rejected > 0) rej_hab = gs_mul_div_i64(avail, rej_hab, units_rejected, &ov);
        units_rejected = avail;
    }
    int64_t clearable = avail - units_rejected;

    /* 3. Independent primary occupancy & sublet/reallocation */
    int64_t bcap = (int64_t)dst->bldg_cap_u + er.cap_delta_u;
    if (bcap < 0) bcap = 0;
    int64_t ecap = gs_mul_div_i64(bcap, cap->cap_mult_bp, 10000, &ov);
    ecap = gs_mul_div_i64(ecap, dis->cap_mult_bp, 10000, &ov);
    int32_t cboost = 10000 + pol->cap_boost_bp;
    if (cboost < 1000) cboost = 1000;
    ecap = gs_mul_div_i64(ecap, cboost, 10000, &ov);
    if (cap->cap_mult_bp == 0) ecap = 0;

    int64_t units_occupied = (clearable < ecap) ? clearable : ecap;
    int64_t rem = clearable - units_occupied;

    int32_t sbp = deco->sublet_bp + er.sublet_delta_bp + pol->sublet_boost_bp;
    sbp = (int32_t)gs_mul_div_i64(sbp, con->sublet_allow_bp, 10000, &ov);
    sbp = (int32_t)gs_clamp_i64(sbp, 0, 8500);
    int64_t cap_sub = gs_mul_div_i64(rem, sbp, 10000, &ov);
    int64_t units_sublet = (rem < cap_sub) ? rem : cap_sub;
    int64_t units_stored = rem - units_sublet;

    int32_t rent_eff = (src->rent_ask_bp * cost->rent_mult_bp) / 10000 - pol->rent_cap_bp;
    if (rent_eff < 100) rent_eff = 100;
    int32_t arr_bp = (int32_t)gs_clamp_i64(
        250 + (rent_eff / 3) + (cost->move_fee_bp / 2) + (dis->evict_add_bp / 2) - (pol->evict_mit_bp / 2) + noise_arr,
        20, 10000);
    int32_t evict_bp = (int32_t)gs_clamp_i64(
        180 + dis->evict_add_bp + (arr_bp / 3) - pol->evict_mit_bp,
        10, 10000);

    res.ledger.units_offered = offered;
    res.ledger.units_occupied = units_occupied;
    res.ledger.units_sublet = units_sublet;
    res.ledger.units_rejected = units_rejected;
    res.ledger.units_lost = units_lost;
    res.ledger.units_stored = units_stored;
    res.hab_rejected = rej_hab;
    res.arrears_bp = arr_bp;
    res.eviction_risk_bp = evict_bp;

    if (units_occupied >= units_sublet && units_occupied >= units_rejected && units_occupied >= units_stored) res.event_kind = 0;
    else if (units_sublet >= units_rejected && units_sublet >= units_stored) res.event_kind = 1;
    else if (rej_hab >= rej_perm && rej_hab >= units_stored) res.event_kind = 2;
    else if (rej_perm >= units_stored) res.event_kind = 3;
    else res.event_kind = 4;

    return res;
}

int32_t gs_compute_eco_metric(uint16_t eco_id, const GsHousingLedger *eco_ledger,
                              int64_t evict_bp_sum, int64_t count) {
    if (eco_id >= GS_NUM_ECOSYSTEMS || eco_ledger->units_offered <= 0 || count <= 0) return 0;
    bool ov = false;
    int64_t occ_bp = gs_mul_div_i64(eco_ledger->units_occupied + eco_ledger->units_sublet,
                                    10000, eco_ledger->units_offered, &ov);
    int64_t avg_ev = evict_bp_sum / count;
    int64_t score = (occ_bp * 7 + (10000 - avg_ev) * 3) / 10;
    return (int32_t)gs_clamp_i64(score, 0, 10000);
}

bool gs_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ctrls_ok) {
    bool fok = true, nok = true;
    GsEntity a = {0, 0, 13, 0, 2, 100, 100, 9200, 9000, 75, 900};
    GsEntity b = {1, 1, 13, 0, 2, 100, 100, 9200, 9000, 75, 900};

    GsPairEvalResult r1 = gs_evaluate_housing_transfer(&a, &b, 0, 0, 1, 3, 0, 0, 0ULL);
    if (!gs_ledger_is_balanced(&r1.ledger) || r1.ledger.units_offered <= 0 || r1.ledger.units_occupied <= 0) fok = false;

    GsEntity c = {2, 2, 4, 0, 1, 100, 100, 5200, 5000, 32, 1100};
    GsEntity d = {3, 3, 4, 1, 2, 100, 100, 5200, 5000, 32, 1100};
    GsPairEvalResult r_good = gs_evaluate_housing_transfer(&c, &d, 0, 0, 2, 2, 2, 0, 0ULL);
    GsPairEvalResult r_poor = gs_evaluate_housing_transfer(&c, &d, 0, 8, 2, 2, 2, 0, 0ULL);
    if (!gs_ledger_is_balanced(&r_good.ledger) || !gs_ledger_is_balanced(&r_poor.ledger) ||
        r_poor.hab_rejected <= r_good.hab_rejected) fok = false;

    GsEntity z = {4, 4, 0, 0, 0, 0, 0, 8000, 8000, 40, 900};
    GsPairEvalResult rz = gs_evaluate_housing_transfer(&z, &z, 0, 0, 0, 2, 0, 0, 10ULL);
    if (rz.ledger.units_offered != 0 || !gs_ledger_is_balanced(&rz.ledger)) nok = false;

    GsEntity zcap = {5, 5, 4, 0, 0, 100, 100, 8000, 8000, 0, 900};
    GsPairEvalResult rzc = gs_evaluate_housing_transfer(&a, &zcap, 0, 0, 0, 0, 2, 0, 0ULL);
    if (!gs_ledger_is_balanced(&rzc.ledger) || rzc.ledger.units_occupied > 0) nok = false;

    if (fixtures_ok) *fixtures_ok = fok;
    if (neg_ctrls_ok) *neg_ctrls_ok = nok;
    return fok && nok;
}
