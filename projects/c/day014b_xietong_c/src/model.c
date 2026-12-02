#include "model.h"
#include "eco_rules.h"
#include "rng.h"

void xt_ledger_add(XtChannelLedger *dst, const XtChannelLedger *src, bool *overflow) {
    dst->units_offered = xt_add_i64(dst->units_offered, src->units_offered, overflow);
    dst->units_used = xt_add_i64(dst->units_used, src->units_used, overflow);
    dst->units_shared = xt_add_i64(dst->units_shared, src->units_shared, overflow);
    dst->units_rejected = xt_add_i64(dst->units_rejected, src->units_rejected, overflow);
    dst->units_lost = xt_add_i64(dst->units_lost, src->units_lost, overflow);
    dst->units_stored = xt_add_i64(dst->units_stored, src->units_stored, overflow);
}

bool xt_ledger_is_balanced(const XtChannelLedger *l) {
    if (l->units_offered < 0 || l->units_used < 0 || l->units_shared < 0 ||
        l->units_rejected < 0 || l->units_lost < 0 || l->units_stored < 0) {
        return false;
    }
    bool ov = false;
    int64_t sum = xt_add_i64(l->units_used, l->units_shared, &ov);
    sum = xt_add_i64(sum, l->units_rejected, &ov);
    sum = xt_add_i64(sum, l->units_lost, &ov);
    sum = xt_add_i64(sum, l->units_stored, &ov);
    return !ov && (sum == l->units_offered);
}

XtPairEvalResult xt_evaluate_channel_transfer(const XtEntity *src, const XtEntity *dst,
                                              uint8_t dis_id, uint8_t sig_id, uint8_t cost_id,
                                              uint8_t cap_id, uint8_t con_id, uint8_t pol_id,
                                              uint64_t pair_noise) {
    XtPairEvalResult res = {0};
    bool ov = false;

    const XtEcosystemDef *seco = &k_ecosystems[src->eco_id];
    const XtEcosystemDef *deco = &k_ecosystems[dst->eco_id];
    const XtDisruptionDef *dis = &k_disruptions[dis_id];
    const XtSignalDef *sig = &k_signals[sig_id];
    const XtCostDef *cost = &k_costs[cost_id];
    const XtCapacityDef *cap = &k_capacities[cap_id];
    const XtContractDef *con = &k_contracts[con_id];
    const XtPolicyDef *pol = &k_policies[pol_id];

    int32_t noise_offer = (int32_t)(((pair_noise & 255ULL) * 21ULL) >> 8) - 10;
    int32_t noise_sir = (int32_t)((((pair_noise >> 8) & 1023ULL) * 401ULL) >> 10) - 200;
    int32_t noise_disp = (int32_t)((((pair_noise >> 18) & 1023ULL) * 301ULL) >> 10) - 150;

    int64_t base_off = ((int64_t)src->slot_offer_u + (int64_t)dst->slot_demand_u) / 2 + noise_offer;
    if (base_off < 0) base_off = 0;
    int64_t offered = xt_mul_div_i64(base_off, dis->offer_mult_bp, 10000, &ov);
    if (offered <= 0) return res;

    /* Negative control C13d: in calm regime D0, POL_5_EmergencyPriority has no distortion */
    int32_t cap_boost = (dis_id == 0 && pol_id == 5) ? 0 : pol->cap_boost_bp;
    int32_t sir_boost = (dis_id == 0 && pol_id == 5) ? 0 : pol->sir_boost_bp;
    int32_t guard_add = (dis_id == 0 && pol_id == 5) ? 0 : pol->guard_add_bp;
    int32_t share_boost = (dis_id == 0 && pol_id == 5) ? 0 : pol->share_boost_bp;

    uint8_t zone_match = (src->band_zone == dst->band_zone) ? 1 : 0;
    int32_t sir_eff = (src->sir_quality_bp + sig->sir_bp) / 2 + sir_boost - dis->sir_pen_bp + noise_sir;
    int32_t power_eff = src->tx_power_bp - (pol->power_cap_bp / 3);
    XtEcoRuleOutcome er = xt_eval_eco_domain_rule(
        dst->eco_id, src->service_class, zone_match, sir_eff, power_eff, pol_id);

    sir_eff = (int32_t)xt_clamp_i64(sir_eff + er.sir_bonus_bp, 0, 10000);

    /* 1. Independent loss: guard-band + attenuation/noise */
    int32_t guard_bp = (int32_t)xt_clamp_i64(seco->guard_bp + er.guard_delta_bp + guard_add, 20, 3500);
    int32_t atten_bp = (int32_t)xt_clamp_i64(deco->atten_bp + er.atten_delta_bp + dis->noise_add_bp - (sir_boost / 4), 20, 4000);
    int64_t lost_guard = xt_mul_div_i64(offered, guard_bp, 10000, &ov);
    int64_t lost_atten = xt_mul_div_i64(offered, atten_bp, 10000, &ov);
    int64_t units_lost = lost_guard + lost_atten;
    if (units_lost > offered) units_lost = offered;
    int64_t avail = offered - units_lost;

    /* 2. Independent rejection: interference SIR deficit + license/zone conflict */
    int32_t sir_def = deco->sir_req_bp - sir_eff;
    int32_t interf_rej_bp = (sir_def > 0) ? (sir_def * 65) / 100 : 0;
    if (zone_match && src->service_class != dst->service_class) interf_rej_bp += 380;
    if (pol_id == 7) interf_rej_bp -= 600;
    interf_rej_bp = (int32_t)xt_clamp_i64(interf_rej_bp, 0, 7500);

    int32_t rights_rej_bp = zone_match ? 80 : (con->excl_lock_bp * 35) / 100;
    rights_rej_bp = (int32_t)xt_clamp_i64(rights_rej_bp, 0, 5000);

    int64_t rej_interf = xt_mul_div_i64(avail, interf_rej_bp, 10000, &ov);
    int64_t rej_rights = xt_mul_div_i64(avail, rights_rej_bp, 10000, &ov);
    int64_t units_rejected = rej_interf + rej_rights;
    if (units_rejected > avail) {
        if (units_rejected > 0) rej_interf = xt_mul_div_i64(avail, rej_interf, units_rejected, &ov);
        units_rejected = avail;
    }
    int64_t clearable = avail - units_rejected;

    /* 3. Independent primary usage & dynamic spectrum sharing */
    int64_t bcap = (int64_t)dst->band_cap_u + er.cap_delta_u;
    if (bcap < 0) bcap = 0;
    int64_t ecap = xt_mul_div_i64(bcap, cap->cap_mult_bp, 10000, &ov);
    ecap = xt_mul_div_i64(ecap, dis->cap_mult_bp, 10000, &ov);
    int32_t cboost = 10000 + cap_boost;
    if (cboost < 1000) cboost = 1000;
    ecap = xt_mul_div_i64(ecap, cboost, 10000, &ov);
    if (cap->cap_mult_bp == 0) ecap = 0;

    int64_t units_used = (clearable < ecap) ? clearable : ecap;
    int64_t rem = clearable - units_used;

    int32_t sbp = deco->share_bp + er.share_delta_bp + share_boost;
    sbp = (int32_t)xt_mul_div_i64(sbp, con->share_allow_bp, 10000, &ov);
    sbp = (int32_t)xt_clamp_i64(sbp, 0, 8500);
    int64_t cap_share = xt_mul_div_i64(rem, sbp, 10000, &ov);
    int64_t units_shared = (rem < cap_share) ? rem : cap_share;
    int64_t units_stored = rem - units_shared;

    int32_t interf_bp = (int32_t)xt_clamp_i64(
        sig->noise_floor_bp + dis->noise_add_bp + (interf_rej_bp / 2) - (sir_boost / 2) - (guard_add / 2),
        50, 10000);
    int32_t disp_bp = (int32_t)xt_clamp_i64(
        400 + dis->dispute_add_bp + (interf_bp / 4) + pol->dispute_delta_bp + noise_disp,
        20, 10000);

    res.ledger.units_offered = offered;
    res.ledger.units_used = units_used;
    res.ledger.units_shared = units_shared;
    res.ledger.units_rejected = units_rejected;
    res.ledger.units_lost = units_lost;
    res.ledger.units_stored = units_stored;
    res.interference_rejected = rej_interf;
    res.coord_cost_k = xt_mul_div_i64(units_used + units_shared, cost->coord_fee_bp, 100, &ov);
    res.interference_bp = interf_bp;
    res.dispute_bp = disp_bp;

    if (units_used >= units_shared && units_used >= units_rejected && units_used >= units_stored) res.event_kind = 0;
    else if (units_shared >= units_rejected && units_shared >= units_stored) res.event_kind = 1;
    else if (rej_interf >= rej_rights && rej_interf >= units_stored) res.event_kind = 2;
    else if (rej_rights >= units_stored) res.event_kind = 3;
    else res.event_kind = 4;

    return res;
}

int32_t xt_compute_eco_metric(uint16_t eco_id, const XtChannelLedger *eco_ledger,
                              int64_t interf_bp_sum, int64_t count) {
    if (eco_id >= XT_NUM_ECOSYSTEMS || eco_ledger->units_offered <= 0 || count <= 0) return 0;
    bool ov = false;
    int64_t util_bp = xt_mul_div_i64(eco_ledger->units_used + eco_ledger->units_shared,
                                     10000, eco_ledger->units_offered, &ov);
    int64_t avg_interf = interf_bp_sum / count;
    int64_t score = (util_bp * 7 + (10000 - avg_interf) * 3) / 10;
    return (int32_t)xt_clamp_i64(score, 0, 10000);
}

bool xt_verify_model_fixtures_and_negatives(bool *fixtures_ok, bool *neg_ctrls_ok) {
    bool fok = true, nok = true;
    XtEntity a = {0, 0, 14, 0, 0, 100, 100, 9200, 6000, 70, 400};
    XtEntity b = {1, 1, 14, 0, 0, 100, 100, 9200, 6000, 70, 400};

    XtPairEvalResult r1 = xt_evaluate_channel_transfer(&a, &b, 0, 0, 1, 3, 0, 0, 0ULL);
    if (!xt_ledger_is_balanced(&r1.ledger) || r1.ledger.units_offered <= 0 || r1.ledger.units_used <= 0) fok = false;

    XtEntity c = {2, 2, 6, 0, 0, 100, 100, 5000, 7000, 28, 1700};
    XtEntity d = {3, 3, 6, 1, 1, 100, 100, 5000, 7000, 28, 1700};
    XtPairEvalResult r_clean = xt_evaluate_channel_transfer(&c, &d, 0, 0, 2, 2, 2, 0, 0ULL);
    XtPairEvalResult r_noisy = xt_evaluate_channel_transfer(&c, &d, 0, 8, 2, 2, 2, 0, 0ULL);
    if (!xt_ledger_is_balanced(&r_clean.ledger) || !xt_ledger_is_balanced(&r_noisy.ledger) ||
        r_noisy.interference_rejected <= r_clean.interference_rejected) fok = false;

    XtEntity z = {4, 4, 0, 0, 0, 0, 0, 8000, 6000, 40, 1000};
    XtPairEvalResult rz = xt_evaluate_channel_transfer(&z, &z, 0, 0, 0, 2, 0, 0, 10ULL);
    if (rz.ledger.units_offered != 0 || !xt_ledger_is_balanced(&rz.ledger)) nok = false;

    XtEntity zcap = {5, 5, 6, 0, 0, 100, 100, 8000, 6000, 0, 1000};
    XtPairEvalResult rzc = xt_evaluate_channel_transfer(&a, &zcap, 0, 0, 0, 0, 2, 0, 0ULL);
    if (!xt_ledger_is_balanced(&rzc.ledger) || rzc.ledger.units_used > 0) nok = false;

    if (fixtures_ok) *fixtures_ok = fok;
    if (neg_ctrls_ok) *neg_ctrls_ok = nok;
    return fok && nok;
}
