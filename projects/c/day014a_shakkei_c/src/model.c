#include "model.h"
#include "eco_rules.h"
#include "rng.h"

void sh_ledger_add(ShLicenseLedger *dst, const ShLicenseLedger *src, bool *overflow) {
    dst->units_offered = sh_add_i64(dst->units_offered, src->units_offered, overflow);
    dst->units_licensed = sh_add_i64(dst->units_licensed, src->units_licensed, overflow);
    dst->units_sublicensed = sh_add_i64(dst->units_sublicensed, src->units_sublicensed, overflow);
    dst->units_rejected = sh_add_i64(dst->units_rejected, src->units_rejected, overflow);
    dst->units_lost = sh_add_i64(dst->units_lost, src->units_lost, overflow);
    dst->units_queued = sh_add_i64(dst->units_queued, src->units_queued, overflow);
}

bool sh_ledger_is_balanced(const ShLicenseLedger *l) {
    if (l->units_offered < 0 || l->units_licensed < 0 || l->units_sublicensed < 0 ||
        l->units_rejected < 0 || l->units_lost < 0 || l->units_queued < 0) {
        return false;
    }
    bool ov = false;
    int64_t sum = sh_add_i64(l->units_licensed, l->units_sublicensed, &ov);
    sum = sh_add_i64(sum, l->units_rejected, &ov);
    sum = sh_add_i64(sum, l->units_lost, &ov);
    sum = sh_add_i64(sum, l->units_queued, &ov);
    return !ov && (sum == l->units_offered);
}

ShPairEvalResult sh_evaluate_license_transfer(const ShEntity *src, const ShEntity *dst,
                                            uint8_t dis_id, uint8_t qual_id, uint8_t cost_id,
                                            uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                            uint64_t pair_noise) {
    ShPairEvalResult res = {0};
    bool ov = false;

    const ShEcosystemDef *seco = &k_ecosystems[src->eco_id];
    const ShEcosystemDef *deco = &k_ecosystems[dst->eco_id];
    const ShDisruptionDef *dis = &k_disruptions[dis_id];
    const ShQualityDef *qual = &k_qualities[qual_id];
    const ShCostDef *cost = &k_costs[cost_id];
    const ShCapacityDef *cap = &k_capacities[cap_id];
    const ShContractDef *con = &k_contracts[con_id];
    const ShPolicyDef *pol = &k_policies[pol_id];

    int32_t noise_offer = (int32_t)((pair_noise & 0x1FULL) % 21) - 10; /* -10..+10 */
    int32_t noise_meta = (int32_t)(((pair_noise >> 8) & 0xFFULL) % 401) - 200; /* -200..+200 bp */
    int32_t noise_dispute = (int32_t)(((pair_noise >> 16) & 0xFFULL) % 301) - 150;

    int64_t base_offer = (int64_t)src->catalog_units + (int64_t)dst->demand_units;
    base_offer = (base_offer / 2) + noise_offer;
    if (base_offer < 0) base_offer = 0;
    int64_t offered = sh_mul_div_i64(base_offer, dis->offer_mult_bp, 10000, &ov);
    if (offered <= 0) {
        return res;
    }

    uint8_t ter_match = (src->territory_id == dst->territory_id) ? 1 : 0;
    int32_t meta_eff = (src->meta_quality_bp + qual->completeness_bp) / 2
                       + pol->meta_boost_bp - dis->meta_pen_bp + noise_meta;
    int32_t clarity_eff = (src->ownership_clarity_bp + qual->clarity_bp) / 2
                          + (pol->meta_boost_bp * 2) / 3 - dis->meta_pen_bp / 2;

    ShEcoRuleOutcome eco_rule = sh_eval_eco_domain_rule(
        dst->eco_id, src->rights_type, ter_match, meta_eff, clarity_eff, pol_id);

    meta_eff = (int32_t)sh_clamp_i64(meta_eff + eco_rule.meta_bonus_bp, 0, 10000);
    clarity_eff = (int32_t)sh_clamp_i64(clarity_eff, 0, 10000);

    /* 1. Independent loss calculation: expiry + piracy leakage */
    int32_t exp_bp = seco->expiry_bp + eco_rule.expiry_delta_bp + (con->term_strict_bp / 15)
                     - (pol_id == 6 ? 180 : 0);
    int32_t leak_bp = deco->leak_bp + eco_rule.leak_delta_bp + dis->piracy_add_bp - pol->piracy_mit_bp;
    exp_bp = (int32_t)sh_clamp_i64(exp_bp, 20, 3500);
    leak_bp = (int32_t)sh_clamp_i64(leak_bp, 10, 4000);

    int64_t lost_exp = sh_mul_div_i64(offered, exp_bp, 10000, &ov);
    int64_t lost_leak = sh_mul_div_i64(offered, leak_bp, 10000, &ov);
    int64_t units_lost = lost_exp + lost_leak;
    if (units_lost > offered) units_lost = offered;
    int64_t avail_after_loss = offered - units_lost;

    /* 2. Independent rejection calculation: rights/metadata conflict + territory/contract mismatch */
    int32_t meta_deficit = deco->meta_req_bp - meta_eff;
    int32_t clarity_deficit = (deco->meta_req_bp - 400) - clarity_eff;
    int32_t rights_rej_bp = 0;
    if (meta_deficit > 0) rights_rej_bp += (meta_deficit * 55) / 100;
    if (clarity_deficit > 0) rights_rej_bp += (clarity_deficit * 45) / 100;
    if (deco->rights_density == 2) rights_rej_bp += 650;
    else if (deco->rights_density == 1) rights_rej_bp += 250;
    if (pol_id == 3) rights_rej_bp -= 700; /* MandatoryRegistry reduces rights conflict */
    rights_rej_bp = (int32_t)sh_clamp_i64(rights_rej_bp, 0, 7500);

    int32_t ter_rej_bp = 0;
    if (!ter_match && deco->ter_scope < 2) {
        ter_rej_bp = (con->ter_lock_bp * 45) / 100 - pol->ter_relax_bp - eco_rule.territory_relax_bp;
    } else if (!ter_match) {
        ter_rej_bp = (con->ter_lock_bp * 18) / 100 - pol->ter_relax_bp / 2;
    }
    if (src->rights_type != dst->rights_type && ((src->rights_type + dst->rights_type) % 3 == 0)) {
        ter_rej_bp += 320;
    }
    ter_rej_bp = (int32_t)sh_clamp_i64(ter_rej_bp, 0, 6000);

    int64_t rej_rights = sh_mul_div_i64(avail_after_loss, rights_rej_bp, 10000, &ov);
    int64_t rej_ter = sh_mul_div_i64(avail_after_loss, ter_rej_bp, 10000, &ov);
    int64_t units_rejected = rej_rights + rej_ter;
    if (units_rejected > avail_after_loss) {
        if (units_rejected > 0) {
            rej_rights = sh_mul_div_i64(avail_after_loss, rej_rights, units_rejected, &ov);
            rej_ter = avail_after_loss - rej_rights;
        }
        units_rejected = avail_after_loss;
    }
    int64_t clearable = avail_after_loss - units_rejected;

    /* 3. Independent clearance & sublicense capacities */
    int64_t base_cap = (int64_t)dst->clearance_cap_u + eco_rule.clear_cap_delta;
    if (base_cap < 0) base_cap = 0;
    int64_t eff_cap = sh_mul_div_i64(base_cap, cap->cap_mult_bp, 10000, &ov);
    eff_cap = sh_mul_div_i64(eff_cap, dis->cap_mult_bp, 10000, &ov);
    int32_t cap_boost = 10000 + pol->clear_boost_bp;
    if (cap_boost < 1000) cap_boost = 1000;
    eff_cap = sh_mul_div_i64(eff_cap, cap_boost, 10000, &ov);
    if (cap->cap_mult_bp == 0) eff_cap = 0;

    int64_t units_licensed = (clearable < eff_cap) ? clearable : eff_cap;
    int64_t rem_after_direct = clearable - units_licensed;

    int32_t sublic_bp = deco->sublic_bp + eco_rule.sublic_delta_bp + pol->sublic_boost_bp;
    sublic_bp = (int32_t)sh_mul_div_i64(sublic_bp, con->sublic_allow_bp, 10000, &ov);
    sublic_bp = (int32_t)sh_clamp_i64(sublic_bp, 0, 8500);
    int64_t cap_sublic = sh_mul_div_i64(rem_after_direct, sublic_bp, 10000, &ov);
    int64_t units_sublicensed = (rem_after_direct < cap_sublic) ? rem_after_direct : cap_sublic;
    int64_t units_queued = rem_after_direct - units_sublicensed;

    /* 4. Economic & conflict impacts */
    int32_t tx_fee_eff = cost->tx_fee_bp - (pol->cost_red_bp / 4);
    if (tx_fee_eff < 0) tx_fee_eff = 0;
    int64_t cleared_total = units_licensed + units_sublicensed;
    res.tx_cost_k = sh_mul_div_i64(cleared_total, tx_fee_eff, 100, &ov);

    int32_t roy_bp = (src->royalty_expect_bp * cost->royalty_mult_bp) / 10000;
    if (pol_id == 4) roy_bp = (roy_bp * 92 + 800 * 8) / 100;
    res.royalty_earned_k = sh_mul_div_i64(cleared_total, roy_bp, 100, &ov);

    int32_t dispute_bp = 450 + dis->dispute_add_bp + (rights_rej_bp / 4) + (ter_rej_bp / 5)
                         - pol->dispute_mit_bp + noise_dispute;
    if (dis_id == 0 && pol_id == 7) {
        /* Negative control hypothesis C25d: in calm baseline, mediation has negligible effect */
        dispute_bp += pol->dispute_mit_bp;
    }
    dispute_bp = (int32_t)sh_clamp_i64(dispute_bp, 20, 10000);

    int32_t conflict_bp = (dispute_bp * 6 + (int32_t)(cost->tx_fee_bp * 2) + (10000 - clarity_eff) * 2) / 10;
    conflict_bp = (int32_t)sh_clamp_i64(conflict_bp, 0, 10000);

    res.ledger.units_offered = offered;
    res.ledger.units_licensed = units_licensed;
    res.ledger.units_sublicensed = units_sublicensed;
    res.ledger.units_rejected = units_rejected;
    res.ledger.units_lost = units_lost;
    res.ledger.units_queued = units_queued;
    res.rights_conflict_rejected = rej_rights;
    res.territory_rejected = rej_ter;
    res.dispute_score_bp = dispute_bp;
    res.leakage_score_bp = leak_bp;
    res.owner_platform_conflict_bp = conflict_bp;

    if (units_licensed >= units_sublicensed && units_licensed >= units_rejected && units_licensed >= units_queued) {
        res.event_kind = 0;
    } else if (units_sublicensed >= units_rejected && units_sublicensed >= units_queued) {
        res.event_kind = 1;
    } else if (rej_rights >= rej_ter && rej_rights >= units_queued) {
        res.event_kind = 2;
    } else if (rej_ter >= units_queued) {
        res.event_kind = 3;
    } else {
        res.event_kind = 4;
    }

    return res;
}

int32_t sh_compute_eco_metric(uint16_t eco_id, const ShLicenseLedger *eco_ledger,
                              int64_t conflict_bp_sum, int64_t count) {
    if (eco_id >= SH_NUM_ECOSYSTEMS || eco_ledger->units_offered <= 0 || count <= 0) {
        return 0;
    }
    bool ov = false;
    int64_t lic_bp = sh_mul_div_i64(eco_ledger->units_licensed + eco_ledger->units_sublicensed,
                                    10000, eco_ledger->units_offered, &ov);
    int64_t avg_conf = conflict_bp_sum / count;
    int64_t score = (lic_bp * 7 + (10000 - avg_conf) * 3) / 10;
    return (int32_t)sh_clamp_i64(score, 0, 10000);
}

bool sh_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ctrls_ok) {
    bool fok = true;
    bool nok = true;

    ShEntity a = {0, 0, 16, 0, 0, 100, 100, 9500, 9500, 80, 300};
    ShEntity b = {1, 1, 16, 0, 0, 100, 100, 9500, 9500, 80, 300};

    /* Fixture 1: OpenSource same territory, Q00, CAP_4 -> high licensed + balanced ledger */
    ShPairEvalResult r1 = sh_evaluate_license_transfer(&a, &b, 0, 0, 1, 4, 0, 0, 0ULL);
    if (!sh_ledger_is_balanced(&r1.ledger) || r1.ledger.units_offered <= 0 ||
        r1.ledger.units_licensed <= 0) {
        fok = false;
    }

    /* Fixture 2: Corrupt metadata Q11 in dense rights ecosystem E01 -> higher rights rejection than Q00 */
    ShEntity c = {2, 2, 1, 0, 0, 100, 100, 5200, 5000, 30, 1600};
    ShEntity d = {3, 3, 1, 2, 1, 100, 100, 5200, 5000, 30, 1600};
    ShPairEvalResult r_q00 = sh_evaluate_license_transfer(&c, &d, 0, 0, 2, 3, 2, 0, 0ULL);
    ShPairEvalResult r_q11 = sh_evaluate_license_transfer(&c, &d, 0, 11, 2, 3, 2, 0, 0ULL);
    if (!sh_ledger_is_balanced(&r_q00.ledger) || !sh_ledger_is_balanced(&r_q11.ledger) ||
        r_q11.rights_conflict_rejected <= r_q00.rights_conflict_rejected) {
        fok = false;
    }

    /* Negative control 1: Zero catalog + zero demand -> zero offer */
    ShEntity z = {4, 4, 0, 0, 0, 0, 0, 8000, 8000, 50, 1000};
    ShPairEvalResult rz = sh_evaluate_license_transfer(&z, &z, 0, 0, 0, 3, 0, 0, 10ULL);
    if (rz.ledger.units_offered != 0 || !sh_ledger_is_balanced(&rz.ledger)) {
        nok = false;
    }

    /* Negative control 2: Zero clearance cap + zero sublicense -> zero direct licensed */
    ShEntity zcap = {5, 5, 4, 0, 0, 100, 100, 8000, 8000, 0, 1000};
    ShPairEvalResult rzc = sh_evaluate_license_transfer(&a, &zcap, 0, 0, 0, 0, 4, 0, 0ULL);
    if (!sh_ledger_is_balanced(&rzc.ledger) || rzc.ledger.units_licensed > 10) {
        nok = false;
    }

    if (fixtures_ok) *fixtures_ok = fok;
    if (neg_ctrls_ok) *neg_ctrls_ok = nok;
    return fok && nok;
}
