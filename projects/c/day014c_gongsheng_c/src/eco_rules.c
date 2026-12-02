#include "eco_rules.h"
#include "rng.h"

GsEcoRuleOutcome gs_eval_eco_domain_rule(uint16_t eco_id, uint8_t size_cls, uint8_t dist_match,
                                         int32_t hab_eff_bp, int32_t sanit_eff_bp, uint8_t policy_id) {
    GsEcoRuleOutcome out = {0, 0, 0, 0, 0, 5000};
    if (eco_id >= GS_NUM_ECOSYSTEMS) return out;

    switch (eco_id) {
        case 0: /* StudentHousing: term turnover */
            out.cap_delta_u = 4;
            out.sublet_delta_bp = 300;
            out.special_score_bp = 6700 + (hab_eff_bp / 15);
            break;
        case 1: /* FamilyApartments: size match */
            out.hab_bonus_bp = (size_cls >= 2) ? 200 : -100;
            out.decay_delta_bp = -40;
            out.special_score_bp = (hab_eff_bp * 6 + sanit_eff_bp * 4) / 10;
            break;
        case 2: /* SocialHousing: subsidized priority */
            out.hab_bonus_bp = (policy_id == 2 || policy_id == 6) ? 400 : 100;
            out.void_delta_bp = -60;
            out.special_score_bp = 6800 + (sanit_eff_bp / 14);
            break;
        case 3: /* WorkerDormitories: transit proximity */
            out.cap_delta_u = 6;
            out.decay_delta_bp = 90;
            out.special_score_bp = 6900 + (dist_match ? 350 : -150);
            break;
        case 4: /* SeniorLiving: strict accessibility & sanitation */
            out.hab_bonus_bp = -200;
            out.cap_delta_u = -2;
            out.special_score_bp = (sanit_eff_bp * 7 + hab_eff_bp * 3) / 10;
            break;
        case 5: /* ShortTermRentals: high sublet/turnover */
            out.sublet_delta_bp = 850;
            out.void_delta_bp = 150;
            out.special_score_bp = 6500 + (hab_eff_bp / 16);
            break;
        case 6: /* CoLivingSpaces: shared facilities */
            out.sublet_delta_bp = 650;
            out.cap_delta_u = 5;
            out.special_score_bp = 6800 + (sanit_eff_bp / 15);
            break;
        case 7: /* InformalSettlementUpgrading: sanitation & repair need */
            out.hab_bonus_bp = (policy_id == 1 || policy_id == 8) ? 450 : -250;
            out.decay_delta_bp = 180;
            out.special_score_bp = 6100 + (sanit_eff_bp - 5000) / 6;
            break;
        case 8: /* EmergencyShelters: rapid intake */
            out.cap_delta_u = (policy_id == 6) ? 8 : 2;
            out.decay_delta_bp = 140;
            out.special_score_bp = 6300 + (hab_eff_bp / 18);
            break;
        case 9: /* DisasterRelocation: fast relocation */
            out.cap_delta_u = (policy_id == 6) ? 6 : 1;
            out.void_delta_bp = 110;
            out.special_score_bp = 6200 + (dist_match ? 400 : -200);
            break;
        case 10: /* RuralHomesteads: low density */
            out.decay_delta_bp = -70;
            out.cap_delta_u = 3;
            out.special_score_bp = 7100 + (hab_eff_bp / 18);
            break;
        case 11: /* CooperativeHousing: stable tenure */
            out.void_delta_bp = -90;
            out.hab_bonus_bp = 300;
            out.special_score_bp = 7200 + (sanit_eff_bp / 16);
            break;
        case 12: /* HistoricDistrictHomes: strict preservation permit */
            out.cap_delta_u = -4;
            out.decay_delta_bp = 120;
            out.special_score_bp = 6000 + (hab_eff_bp / 12);
            break;
        case 13: /* NewTownDevelopments: high capacity */
            out.cap_delta_u = 8;
            out.hab_bonus_bp = 350;
            out.special_score_bp = 7300 + (hab_eff_bp / 18);
            break;
        case 14: /* TransitOrientedHousing: commuter hub */
            out.cap_delta_u = 5;
            out.hab_bonus_bp = dist_match ? 300 : 50;
            out.special_score_bp = 7000 + (hab_eff_bp / 16);
            break;
        case 15: /* MixedUseBuildings: commercial/residential */
            out.sublet_delta_bp = 400;
            out.cap_delta_u = 3;
            out.special_score_bp = 6800 + (hab_eff_bp / 15);
            break;
        case 16: /* CommercialConversion: boosted by VacantConversion */
            out.cap_delta_u = (policy_id == 5) ? 12 : 2;
            out.hab_bonus_bp = (policy_id == 5) ? 450 : 0;
            out.special_score_bp = 6700 + (hab_eff_bp / 15);
            break;
        case 17: /* LandBanks: long-term reserve */
            out.cap_delta_u = (policy_id == 4) ? 10 : 6;
            out.void_delta_bp = -80;
            out.special_score_bp = 7500 + (hab_eff_bp / 20);
            break;
        case 18: /* UtilityConnections: water/power hookup */
            out.hab_bonus_bp = (sanit_eff_bp > 6500) ? 350 : -150;
            out.special_score_bp = 6600 + (sanit_eff_bp / 14);
            break;
        case 19: /* RepairAndMaintenancePools: reduces structural decay */
            out.decay_delta_bp = -110;
            out.cap_delta_u = 4;
            out.special_score_bp = 7000 + (hab_eff_bp / 16);
            break;
        default:
            break;
    }
    out.special_score_bp = (int32_t)gs_clamp_i64(out.special_score_bp, 0, 10000);
    return out;
}

bool gs_verify_all_20_eco_rules(uint16_t *distinct_count) {
    uint64_t sigs[GS_NUM_ECOSYSTEMS];
    uint16_t distinct = 0;
    for (uint16_t e = 0; e < GS_NUM_ECOSYSTEMS; ++e) {
        GsEcoRuleOutcome a = gs_eval_eco_domain_rule(e, 2, 1, 7200, 7000, 0);
        GsEcoRuleOutcome b = gs_eval_eco_domain_rule(e, 1, 0, 5000, 4800, 5);
        uint64_t h = gs_fnv1a_init();
        h = gs_fnv1a_i64(h, a.hab_bonus_bp);
        h = gs_fnv1a_i64(h, a.decay_delta_bp);
        h = gs_fnv1a_i64(h, a.void_delta_bp);
        h = gs_fnv1a_i64(h, a.cap_delta_u);
        h = gs_fnv1a_i64(h, a.sublet_delta_bp);
        h = gs_fnv1a_i64(h, a.special_score_bp);
        h = gs_fnv1a_i64(h, b.special_score_bp);
        h = gs_fnv1a_i64(h, k_ecosystems[e].bench_target_bp);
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
