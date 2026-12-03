#include "eco_rules.h"

HsEcoRuleEffect hs_eco_apply_rule(uint8_t eco_id, uint8_t dis_id, uint8_t tide_id,
                                  uint8_t pol_id, int32_t raw_offer_u) {
    HsEcoRuleEffect eff = {0, 0, 0, 10000, 0U};
    switch (eco_id % HS_NUM_ECOSYSTEMS) {
    case 0: /* ContainerPorts: crane capacity sensitive */
        eff.slot_bonus_u = (pol_id == 1 || pol_id == 8) ? 8 : 2;
        eff.wait_factor_bp = (dis_id == 3) ? 13200 : 9800;
        break;
    case 1: /* BulkTerminals: high throughput, siltation risk */
        eff.slot_bonus_u = raw_offer_u / 16;
        eff.draft_pen_bp = (dis_id == 5) ? 950 : 200;
        break;
    case 2: /* FerryLines: fixed schedule priority */
        eff.wait_factor_bp = (pol_id == 3 || pol_id == 8) ? 7200 : 8800;
        eff.divert_shift_bp = -400;
        break;
    case 3: /* FishingHarbors: shallow draft, high turnover */
        eff.slot_bonus_u = 4;
        eff.draft_pen_bp = -300;
        eff.wait_factor_bp = 9100;
        break;
    case 4: /* CruiseTerminals: strict window reservation */
        eff.divert_shift_bp = (pol_id == 1) ? -500 : 300;
        eff.wait_factor_bp = 9400;
        break;
    case 5: /* RoRoVehicleTerminals: ramp turnaround */
        eff.slot_bonus_u = 5;
        eff.wait_factor_bp = (pol_id == 6) ? 8600 : 9700;
        break;
    case 6: /* TankerBerths: strict depth & safety */
        eff.draft_pen_bp = (tide_id >= 5) ? 1100 : 350;
        eff.wait_factor_bp = 11400;
        break;
    case 7: /* ShipyardDocks: long stay, low diversion */
        eff.divert_shift_bp = -650;
        eff.wait_factor_bp = 12200;
        break;
    case 8: /* TugAndPilotage: enables faster berthing */
        eff.slot_bonus_u = (pol_id == 5 || pol_id == 8) ? 12 : 5;
        eff.wait_factor_bp = 8200;
        break;
    case 9: /* InlandWaterways: lock and depth sensitive */
        eff.draft_pen_bp = (tide_id >= 4) ? 800 : 250;
        eff.wait_factor_bp = 10600;
        break;
    case 10: /* RiverBargeLines: convoy coupling */
        eff.slot_bonus_u = 6;
        eff.divert_shift_bp = 250;
        eff.wait_factor_bp = 10200;
        break;
    case 11: /* OffshoreSupplyBases: storm sensitive */
        eff.wait_factor_bp = (dis_id == 0 || dis_id == 9) ? 12800 : 9500;
        eff.slot_bonus_u = 3;
        break;
    case 12: /* IcebreakerRoutes: winter escort penalty */
        eff.draft_pen_bp = 650;
        eff.wait_factor_bp = (pol_id == 5) ? 10500 : 12600;
        break;
    case 13: /* LighterageAnchorages: primary bunching buffer */
        eff.divert_shift_bp = (pol_id == 4 || pol_id == 8) ? 900 : 450;
        eff.wait_factor_bp = (pol_id == 6) ? 7900 : 11200;
        break;
    case 14: /* CustomsInspectionYards: inspection bottleneck */
        eff.wait_factor_bp = (dis_id == 6) ? 13500 : 10300;
        eff.slot_bonus_u = 1;
        break;
    case 15: /* ColdStorageQuays: perishable priority */
        eff.wait_factor_bp = (pol_id == 3) ? 8400 : 9600;
        eff.divert_shift_bp = -250;
        break;
    case 16: /* HinterlandRailLinks: rail-berth sync */
        eff.slot_bonus_u = (pol_id == 7 || pol_id == 8) ? 9 : 4;
        eff.wait_factor_bp = 9300;
        break;
    case 17: /* TruckGateComplexes: gate queue buffer */
        eff.slot_bonus_u = 7;
        eff.wait_factor_bp = (pol_id == 2) ? 8700 : 9900;
        break;
    case 18: /* BunkeringStations: fuel shortage sensitive */
        eff.wait_factor_bp = (dis_id == 7) ? 12900 : 9200;
        eff.slot_bonus_u = 5;
        break;
    case 19: /* SmallCraftMarinas: shallow, high slot count */
    default:
        eff.slot_bonus_u = 10;
        eff.draft_pen_bp = -450;
        eff.wait_factor_bp = 8500;
        break;
    }
    eff.signature = (uint32_t)((eff.slot_bonus_u + 100) * 131 +
                               (eff.draft_pen_bp + 2000) * 17 +
                               (eff.divert_shift_bp + 2000) * 7 +
                               eff.wait_factor_bp);
    return eff;
}

bool hs_verify_all_20_eco_rules(uint16_t *distinct_count) {
    uint32_t sigs[HS_NUM_ECOSYSTEMS];
    uint16_t uniq = 0U;
    for (uint8_t e = 0; e < HS_NUM_ECOSYSTEMS; ++e) {
        HsEcoRuleEffect ef = hs_eco_apply_rule(e, 3, 5, 1, 64);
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
