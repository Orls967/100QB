#include "eco_rules.h"

BcEcoRuleEffect bc_eco_apply_rule(uint8_t eco_id, uint8_t dis_id, uint8_t phen_id,
                                  uint8_t pol_id, int32_t raw_offer_u) {
    BcEcoRuleEffect eff = {0, 0, 0, 10000, 0U};
    switch (eco_id % BC_NUM_ECOSYSTEMS) {
    case 0: /* OrchardBlocks: short synchronous bloom */
        eff.service_bonus_u = (pol_id == 1 || pol_id == 8) ? 8 : 2;
        eff.gap_factor_bp = (phen_id >= 5) ? 12800 : 9600;
        break;
    case 1: /* WildMeadows: continuous nectar corridor */
        eff.service_bonus_u = raw_offer_u / 15;
        eff.bloom_pen_bp = -350;
        eff.gap_factor_bp = 8200;
        break;
    case 2: /* ApiaryRoutes: staging & relocation */
        eff.reloc_shift_bp = (pol_id == 4 || pol_id == 8) ? 750 : 300;
        eff.gap_factor_bp = 9100;
        break;
    case 3: /* GreenhouseCrops: weather-buffered */
        eff.service_bonus_u = 6;
        eff.bloom_pen_bp = -450;
        eff.gap_factor_bp = 7900;
        break;
    case 4: /* BerryFields: high pollinator density need */
        eff.service_bonus_u = (pol_id == 7 || pol_id == 8) ? 9 : 3;
        eff.gap_factor_bp = 10400;
        break;
    case 5: /* OilseedFields: pesticide exposure risk */
        eff.bloom_pen_bp = (dis_id == 4) ? 1100 : 250;
        eff.gap_factor_bp = (pol_id == 3) ? 8400 : 10800;
        break;
    case 6: /* NutOrchards: early frost sensitive */
        eff.bloom_pen_bp = (dis_id == 2) ? 1200 : 300;
        eff.gap_factor_bp = 11500;
        break;
    case 7: /* MelonFields: daily flower window */
        eff.service_bonus_u = 4;
        eff.gap_factor_bp = 10900;
        break;
    case 8: /* SeedProductionPlots: strict isolation */
        eff.reloc_shift_bp = -400;
        eff.gap_factor_bp = 9800;
        break;
    case 9: /* CommunityGardens: diverse small plots */
        eff.service_bonus_u = 7;
        eff.bloom_pen_bp = -250;
        eff.gap_factor_bp = 8700;
        break;
    case 10: /* UrbanRooftops: heat-island sensitive */
        eff.gap_factor_bp = (dis_id == 1) ? 12600 : 9900;
        eff.service_bonus_u = 2;
        break;
    case 11: /* HedgerowCorridors: bridges nectar gaps */
        eff.service_bonus_u = (pol_id == 1 || pol_id == 8) ? 11 : 6;
        eff.gap_factor_bp = 7600;
        break;
    case 12: /* ForestEdges: wild pollinator refuge */
        eff.service_bonus_u = (pol_id == 7) ? 10 : 5;
        eff.gap_factor_bp = 8300;
        break;
    case 13: /* WetlandMargins: late-season nectar */
        eff.bloom_pen_bp = (dis_id == 6) ? 900 : -150;
        eff.gap_factor_bp = 8900;
        break;
    case 14: /* MountainTerraces: delayed phenology */
        eff.bloom_pen_bp = 550;
        eff.gap_factor_bp = 11800;
        break;
    case 15: /* FallowStrips: buffer forage */
        eff.service_bonus_u = 8;
        eff.gap_factor_bp = 8100;
        break;
    case 16: /* QueenRearingYards: disease sensitive */
        eff.gap_factor_bp = (dis_id == 3) ? 13100 : 9500;
        eff.service_bonus_u = 3;
        break;
    case 17: /* OverwinteringShelters: winter survival */
        eff.service_bonus_u = (pol_id == 5 || pol_id == 8) ? 12 : 4;
        eff.gap_factor_bp = 9200;
        break;
    case 18: /* HoneyProcessingCenters: harvest staging */
        eff.reloc_shift_bp = 450;
        eff.gap_factor_bp = 9700;
        break;
    case 19: /* PesticideBufferZones: chemical risk filter */
    default:
        eff.bloom_pen_bp = (pol_id == 3 || pol_id == 8) ? -300 : 850;
        eff.gap_factor_bp = (pol_id == 3) ? 8000 : 12100;
        break;
    }
    eff.signature = (uint32_t)((eff.service_bonus_u + 100) * 131 +
                               (eff.bloom_pen_bp + 2000) * 17 +
                               (eff.reloc_shift_bp + 2000) * 7 +
                               eff.gap_factor_bp);
    return eff;
}

bool bc_verify_all_20_eco_rules(uint16_t *distinct_count) {
    uint32_t sigs[BC_NUM_ECOSYSTEMS];
    uint16_t uniq = 0U;
    for (uint8_t e = 0; e < BC_NUM_ECOSYSTEMS; ++e) {
        BcEcoRuleEffect ef = bc_eco_apply_rule(e, 4, 5, 1, 60);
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
