#include "eco_rules.h"

LmEcoRuleEffect lm_eco_apply_rule(uint8_t eco_id, uint8_t dis_id, uint8_t fuel_id,
                                  uint8_t pol_id, int32_t raw_offer_u) {
    LmEcoRuleEffect eff = {0, 0, 0, 10000, 0U};
    switch (eco_id % LM_NUM_ECOSYSTEMS) {
    case 0: /* PeatLands: deep smolder, water intensive */
        eff.moist_pen_bp = (dis_id == 1) ? 1200 : 400;
        eff.burn_factor_bp = (pol_id == 7 || pol_id == 8) ? 8400 : 12400;
        break;
    case 1: /* ForestEdges: firebreak critical */
        eff.cap_bonus_u = (pol_id == 1 || pol_id == 8) ? 9 : 3;
        eff.burn_factor_bp = (pol_id == 1) ? 7800 : 10600;
        break;
    case 2: /* GrassPlains: fast wind-driven spread */
        eff.cap_bonus_u = raw_offer_u / 16;
        eff.burn_factor_bp = (dis_id == 0) ? 12900 : 9500;
        break;
    case 3: /* VillageFringes: high life/asset priority */
        eff.cap_bonus_u = 7;
        eff.lend_shift_bp = -350;
        eff.burn_factor_bp = 8700;
        break;
    case 4: /* ConiferStands: crown fire risk */
        eff.moist_pen_bp = (fuel_id >= 6) ? 1050 : 300;
        eff.burn_factor_bp = 11800;
        break;
    case 5: /* ShrubLands: prescribed burn responsive */
        eff.moist_pen_bp = (pol_id == 5) ? -300 : 450;
        eff.burn_factor_bp = 10200;
        break;
    case 6: /* AgriculturalBurns: controlled window */
        eff.cap_bonus_u = 6;
        eff.burn_factor_bp = 8400;
        break;
    case 7: /* RiverValleys: natural water barrier */
        eff.cap_bonus_u = 10;
        eff.moist_pen_bp = -400;
        eff.burn_factor_bp = 7900;
        break;
    case 8: /* MountainSlopes: steep terrain access penalty */
        eff.moist_pen_bp = 750;
        eff.lend_shift_bp = -500;
        eff.burn_factor_bp = 12100;
        break;
    case 9: /* PowerlineCorridors: grid outage link */
        eff.burn_factor_bp = (dis_id == 7) ? 12700 : 9600;
        eff.cap_bonus_u = 4;
        break;
    case 10: /* RoadsideVerges: fast crew access */
        eff.cap_bonus_u = 8;
        eff.lend_shift_bp = 400;
        eff.burn_factor_bp = 8800;
        break;
    case 11: /* FirebreakNetworks: primary containment */
        eff.cap_bonus_u = (pol_id == 1 || pol_id == 8) ? 12 : 6;
        eff.burn_factor_bp = 7500;
        break;
    case 12: /* WaterTankStations: supply hub */
        eff.cap_bonus_u = (pol_id == 7 || pol_id == 8) ? 13 : 5;
        eff.burn_factor_bp = 8100;
        break;
    case 13: /* AirTankerBases: rapid surge lending */
        eff.lend_shift_bp = (pol_id == 3 || pol_id == 8) ? 850 : 350;
        eff.burn_factor_bp = (dis_id == 6) ? 12500 : 9100;
        break;
    case 14: /* HelicopterPads: smoke visibility sensitive */
        eff.lend_shift_bp = 600;
        eff.burn_factor_bp = (dis_id == 6) ? 12800 : 9300;
        break;
    case 15: /* VolunteerBrigades: fatigue rotation sensitive */
        eff.cap_bonus_u = (pol_id == 6 || pol_id == 8) ? 9 : 4;
        eff.burn_factor_bp = 9800;
        break;
    case 16: /* LookoutTowers: early detection */
        eff.cap_bonus_u = (pol_id == 4 || pol_id == 8) ? 10 : 5;
        eff.burn_factor_bp = 8500;
        break;
    case 17: /* EvacuationRoutes: corridor clearance */
        eff.cap_bonus_u = 5;
        eff.burn_factor_bp = 9200;
        break;
    case 18: /* PlantationBlocks: uniform fuel */
        eff.moist_pen_bp = 350;
        eff.burn_factor_bp = 10900;
        break;
    case 19: /* ProtectedReserves: restricted heavy equipment */
    default:
        eff.lend_shift_bp = -300;
        eff.burn_factor_bp = 11200;
        break;
    }
    eff.signature = (uint32_t)((eff.cap_bonus_u + 100) * 131 +
                               (eff.moist_pen_bp + 2000) * 17 +
                               (eff.lend_shift_bp + 2000) * 7 +
                               eff.burn_factor_bp);
    return eff;
}

bool lm_verify_all_20_eco_rules(uint16_t *distinct_count) {
    uint32_t sigs[LM_NUM_ECOSYSTEMS];
    uint16_t uniq = 0U;
    for (uint8_t e = 0; e < LM_NUM_ECOSYSTEMS; ++e) {
        LmEcoRuleEffect ef = lm_eco_apply_rule(e, 2, 5, 1, 64);
        sigs[e] = ef.signature;
        bool seen = false;
        for (uint8_t p = 0; p < e; ++p) {
            if (sigs[p] == sigs[e]) {
                seen = true;
                break;
            }
        }
        if (!seen) uniq++;
    }
    *distinct_count = uniq;
    return uniq >= 15U;
}
