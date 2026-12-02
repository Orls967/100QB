#include "eco_rules.h"
#include "rng.h"

XtEcoRuleOutcome xt_eval_eco_domain_rule(uint16_t eco_id, uint8_t svc_class, uint8_t zone_match,
                                         int32_t sir_eff_bp, int32_t power_eff_bp, uint8_t policy_id) {
    XtEcoRuleOutcome out = {0, 0, 0, 0, 0, 5000};
    if (eco_id >= XT_NUM_ECOSYSTEMS) return out;

    switch (eco_id) {
        case 0: /* CellularUrban: dense cell reuse */
            out.sir_bonus_bp = (policy_id == 7) ? 350 : -150;
            out.cap_delta_u = 4;
            out.special_score_bp = (sir_eff_bp * 6 + power_eff_bp * 4) / 10;
            break;
        case 1: /* CellularRural: wide area attenuation */
            out.atten_delta_bp = 140;
            out.cap_delta_u = 2;
            out.special_score_bp = 6900 + (power_eff_bp - 5000) / 8;
            break;
        case 2: /* FixedWirelessAccess: directional links */
            out.sir_bonus_bp = zone_match ? 250 : -100;
            out.guard_delta_bp = -40;
            out.special_score_bp = 6800 + (sir_eff_bp / 15);
            break;
        case 3: /* BroadcastRadio: strict guard-band */
            out.guard_delta_bp = 160;
            out.sir_bonus_bp = 200;
            out.special_score_bp = 6600 + (sir_eff_bp / 14);
            break;
        case 4: /* BroadcastTv: wideband mux */
            out.guard_delta_bp = 210;
            out.cap_delta_u = -2;
            out.special_score_bp = 6400 + (sir_eff_bp / 16);
            break;
        case 5: /* PublicSafetyRadio: emergency preemption */
            out.sir_bonus_bp = (policy_id == 5) ? 550 : 150;
            out.share_delta_bp = -300;
            out.special_score_bp = (sir_eff_bp * 7 + 2500) / 10;
            break;
        case 6: /* AviationComms: ultra-strict SIR */
            out.sir_bonus_bp = -250;
            out.guard_delta_bp = 120;
            out.cap_delta_u = -3;
            out.special_score_bp = (sir_eff_bp * 8) / 10;
            break;
        case 7: /* MaritimeComms: coastal distress */
            out.atten_delta_bp = 80;
            out.sir_bonus_bp = (policy_id == 5) ? 400 : 50;
            out.special_score_bp = 6300 + (sir_eff_bp / 15);
            break;
        case 8: /* RailwaySignaling: zero-interference lock */
            out.sir_bonus_bp = -180;
            out.guard_delta_bp = 140;
            out.special_score_bp = (sir_eff_bp * 75) / 100;
            break;
        case 9: /* UtilityTelemetry: scheduled narrowband */
            out.cap_delta_u = 5;
            out.atten_delta_bp = -60;
            out.special_score_bp = 7000 + (sir_eff_bp / 18);
            break;
        case 10: /* IoTLowPower: duty-cycle sharing */
            out.sir_bonus_bp = 500;
            out.share_delta_bp = 650;
            out.cap_delta_u = 10;
            out.special_score_bp = 7900 + (sir_eff_bp / 20);
            break;
        case 11: /* SatelliteUplink: EIRP power cap */
            out.sir_bonus_bp = (policy_id == 3) ? 450 : -150;
            out.cap_delta_u = -2;
            out.special_score_bp = 6100 + (power_eff_bp / 14);
            break;
        case 12: /* SatelliteDownlink: solar/rain fade */
            out.atten_delta_bp = 180;
            out.sir_bonus_bp = -100;
            out.special_score_bp = 6300 + (sir_eff_bp / 15);
            break;
        case 13: /* MicrowaveBackhaul: fade margin */
            out.sir_bonus_bp = zone_match ? 300 : -150;
            out.cap_delta_u = 2;
            out.special_score_bp = 6600 + (sir_eff_bp / 14);
            break;
        case 14: /* WifiUnlicensed: CCA dynamic share */
            out.sir_bonus_bp = 650;
            out.share_delta_bp = 950;
            out.cap_delta_u = 12;
            out.special_score_bp = 8100 + (sir_eff_bp / 22);
            break;
        case 15: /* IndustrialPrivateNetworks: slice isolation */
            out.guard_delta_bp = 90;
            out.sir_bonus_bp = 180;
            out.special_score_bp = 6500 + (sir_eff_bp / 15);
            break;
        case 16: /* EmergencyRelief: rapid allocation */
            out.cap_delta_u = (policy_id == 5) ? 8 : 1;
            out.sir_bonus_bp = 200;
            out.special_score_bp = 6200 + (svc_class * 120);
            break;
        case 17: /* CommunityRadio: low power local */
            out.sir_bonus_bp = 350;
            out.share_delta_bp = 450;
            out.special_score_bp = 7500 + (sir_eff_bp / 20);
            break;
        case 18: /* AmateurRadio: experimental band plan */
            out.sir_bonus_bp = 750;
            out.share_delta_bp = 1050;
            out.cap_delta_u = 14;
            out.special_score_bp = 8300 + (sir_eff_bp / 24);
            break;
        case 19: /* ScientificSensing: quiet zone */
            out.sir_bonus_bp = -400;
            out.guard_delta_bp = 260;
            out.cap_delta_u = -4;
            out.special_score_bp = (sir_eff_bp * 85) / 100 - 400;
            break;
        default:
            break;
    }
    out.special_score_bp = (int32_t)xt_clamp_i64(out.special_score_bp, 0, 10000);
    return out;
}

bool xt_verify_all_20_eco_rules(uint16_t *distinct_count) {
    uint64_t sigs[XT_NUM_ECOSYSTEMS];
    uint16_t distinct = 0;
    for (uint16_t e = 0; e < XT_NUM_ECOSYSTEMS; ++e) {
        XtEcoRuleOutcome a = xt_eval_eco_domain_rule(e, 1, 1, 7000, 6200, 0);
        XtEcoRuleOutcome b = xt_eval_eco_domain_rule(e, 2, 0, 5000, 7400, 5);
        uint64_t h = xt_fnv1a_init();
        h = xt_fnv1a_i64(h, a.sir_bonus_bp);
        h = xt_fnv1a_i64(h, a.guard_delta_bp);
        h = xt_fnv1a_i64(h, a.atten_delta_bp);
        h = xt_fnv1a_i64(h, a.cap_delta_u);
        h = xt_fnv1a_i64(h, a.share_delta_bp);
        h = xt_fnv1a_i64(h, a.special_score_bp);
        h = xt_fnv1a_i64(h, b.special_score_bp);
        h = xt_fnv1a_i64(h, k_ecosystems[e].bench_target_bp);
        sigs[e] = h;
        bool seen = false;
        for (uint16_t j = 0; j < e; ++j) {
            if (sigs[j] == h) { seen = true; break; }
        }
        if (!seen) distinct++;
    }
    if (distinct_count) *distinct_count = distinct;
    return distinct >= 15;
}
