#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

static const LmEcosystemSpec LM_ECO_TABLE[LM_NUM_ECOSYSTEMS] = {
    {0, "E00", "PeatLands", "peat_smolder_bp", 2, 4200, 190, 290, 68, 2100, 5600, 7100},
    {1, "E01", "ForestEdges", "edge_contain_bp", 2, 5400, 150, 220, 78, 1700, 4900, 7600},
    {2, "E02", "GrassPlains", "grass_spread_bp", 1, 4800, 120, 180, 88, 1400, 3900, 8100},
    {3, "E03", "VillageFringes", "fringe_protect_bp", 2, 6200, 110, 240, 84, 1500, 5200, 8300},
    {4, "E04", "ConiferStands", "crown_fire_bp", 2, 4600, 175, 270, 72, 1850, 5800, 7200},
    {5, "E05", "ShrubLands", "shrub_intensity_bp", 1, 4900, 145, 210, 80, 1600, 4400, 7500},
    {6, "E06", "AgriculturalBurns", "ag_escape_bp", 0, 5900, 105, 130, 90, 1200, 3500, 8400},
    {7, "E07", "RiverValleys", "valley_water_bp", 1, 7100, 95, 110, 94, 1300, 4100, 8600},
    {8, "E08", "MountainSlopes", "slope_access_bp", 2, 5100, 210, 250, 62, 2300, 6300, 6800},
    {9, "E09", "PowerlineCorridors", "corridor_spark_bp", 1, 5600, 130, 195, 82, 1550, 4700, 7800},
    {10, "E10", "RoadsideVerges", "verge_ignition_bp", 0, 6000, 115, 140, 92, 1150, 3400, 8500},
    {11, "E11", "FirebreakNetworks", "break_hold_bp", 2, 7400, 85, 95, 96, 1900, 4200, 8800},
    {12, "E12", "WaterTankStations", "tank_refill_bp", 2, 7800, 80, 75, 98, 2200, 3800, 8900},
    {13, "E13", "AirTankerBases", "air_sortie_bp", 2, 6900, 125, 150, 86, 2500, 6700, 8000},
    {14, "E14", "HelicopterPads", "heli_bucket_bp", 2, 6600, 135, 160, 84, 2400, 6400, 7900},
    {15, "E15", "VolunteerBrigades", "vol_dispatch_bp", 1, 6100, 140, 145, 76, 1650, 3100, 7700},
    {16, "E16", "LookoutTowers", "detect_lead_bp", 1, 6800, 90, 100, 80, 1100, 3600, 8450},
    {17, "E17", "EvacuationRoutes", "route_clear_bp", 2, 6500, 100, 175, 89, 1450, 4800, 8200},
    {18, "E18", "PlantationBlocks", "timber_loss_bp", 0, 5200, 165, 205, 74, 1750, 5100, 7400},
    {19, "E19", "ProtectedReserves", "reserve_eco_bp", 2, 5700, 180, 230, 70, 2000, 5900, 7300}
};

static const char *LM_FAMILIES[LM_NUM_FAMILIES] = {
    "KomandanRegu", "PengaturPengerahan", "JuruCuacaApi", "OperatorTangki",
    "PengawasSekatApi", "PenjagaMenara", "KoordinatorRelawan", "PilotTangkiUdara",
    "OperatorHelikopter", "AnalisBahanBakar", "PetugasAksesAir", "PengelolaEvakuasi",
    "TeknisiPompa", "PengawasKoridor", "PenilaiKelembapan", "KoordinatorPinjam",
    "PetugasLogistik", "PemantauAsap", "PengaturRotasi", "OperatorBuldoser",
    "PelindungLahanGambut", "AuditorKesiapsiagaan"
};

static const char *LM_TIERS[LM_ROLES_PER_FAMILY] = {
    "Utama", "Senior", "Operasional", "Madya", "Lapangan",
    "ShiftA", "ShiftB", "Koordinasi", "Analis", "Audit"
};

void lm_registry_init(LmRegistry *reg, uint64_t master_seed) {
    memset(reg, 0, sizeof(*reg));
    for (uint8_t e = 0; e < LM_NUM_ECOSYSTEMS; ++e) {
        reg->ecos[e] = LM_ECO_TABLE[e];
    }

    for (uint16_t r = 0; r < LM_NUM_ROLES; ++r) {
        uint8_t fam = (uint8_t)(r / LM_ROLES_PER_FAMILY);
        uint8_t tier = (uint8_t)(r % LM_ROLES_PER_FAMILY);
        LmRoleSpec *rs = &reg->roles[r];
        rs->id = r;
        rs->family_id = fam;
        rs->tier = tier;
        snprintf(rs->code, sizeof(rs->code), "R%03u", (unsigned)r);
        snprintf(rs->name, sizeof(rs->name), "%s_%s", LM_FAMILIES[fam], LM_TIERS[tier]);
        snprintf(rs->jobdesk, sizeof(rs->jobdesk),
                 "F%02u-T%u: kerahkan unit pemadam %s jenjang %s",
                 (unsigned)fam, (unsigned)tier, LM_FAMILIES[fam], LM_TIERS[tier]);
        rs->auth_cap_u = (uint16_t)(44U + (uint16_t)(9U - tier) * 8U + (uint16_t)(fam % 5U) * 4U);
        rs->action_mask = LM_ACT_OFFER | LM_ACT_DEPLOY | LM_ACT_QUEUE;
        if (tier < 5U) rs->action_mask |= LM_ACT_LEND;
        if (fam == 4U || fam == 19U) rs->action_mask |= LM_ACT_FIREBREAK;
        if (fam == 3U || fam == 10U || fam == 12U) rs->action_mask |= LM_ACT_WATER;
        if (fam == 18U || fam == 6U) rs->action_mask |= LM_ACT_ROTATE;
    }

    for (uint16_t e = 0; e < LM_NUM_ENTITIES; ++e) {
        LmEntity *ent = &reg->entities[e];
        uint8_t eco_id = (uint8_t)(e / LM_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)(e % LM_NUM_ROLES);
        const LmEcosystemSpec *eco = &reg->ecos[eco_id];
        uint64_t eseed = lm_derive_seed(master_seed, (uint64_t)e, (uint64_t)eco_id + 23ULL);
        LmRng rng;
        lm_xoshiro256_init(&rng, eseed);

        ent->id = e;
        ent->eco_id = eco_id;
        ent->role_id = role_id;
        ent->sector_id = (uint8_t)((e + lm_xoshiro256_range(&rng, 6)) % 6);
        ent->fuel_cls = (uint8_t)((e + eco->priority_tier + lm_xoshiro256_range(&rng, 5)) % 5);
        ent->cap_offer_u = (int32_t)(60 + (int32_t)lm_xoshiro256_range(&rng, 66));
        ent->cap_demand_u = (int32_t)(55 + (int32_t)lm_xoshiro256_range(&rng, 70));
        ent->firebreak_bp = (int32_t)(5000 + (2 - eco->priority_tier) * 400 +
                                      (int32_t)lm_xoshiro256_range(&rng, 3100));
        ent->water_access_bp = (int32_t)(4800 + (int32_t)lm_xoshiro256_range(&rng, 3600));
        ent->tank_cap_u = eco->tank_cap_u + (int32_t)lm_xoshiro256_range(&rng, 24);
        ent->deploy_ask_bp = eco->deploy_cost_bp + (int32_t)lm_xoshiro256_range(&rng, 390);
        ent->burn_risk_bp = 1150 + (int32_t)eco->priority_tier * 330 +
                            (int32_t)lm_xoshiro256_range(&rng, 880);

        reg->role_counts[role_id]++;
        reg->eco_counts[eco_id]++;
    }
}

bool lm_registry_audit(const LmRegistry *reg, uint16_t *unused_roles,
                       uint16_t *min_role_use, uint16_t *min_eco_cnt,
                       uint16_t *dup_jobdesks, uint16_t *bad_entities) {
    uint16_t unused = 0U, min_r = 65535U, min_e = 65535U, dups = 0U, bad = 0U;
    for (uint16_t r = 0; r < LM_NUM_ROLES; ++r) {
        if (reg->role_counts[r] == 0U) unused++;
        if (reg->role_counts[r] < min_r) min_r = reg->role_counts[r];
        for (uint16_t r2 = (uint16_t)(r + 1U); r2 < LM_NUM_ROLES; ++r2) {
            if (strcmp(reg->roles[r].jobdesk, reg->roles[r2].jobdesk) == 0) dups++;
        }
    }
    for (uint8_t e = 0; e < LM_NUM_ECOSYSTEMS; ++e) {
        if (reg->eco_counts[e] < min_e) min_e = reg->eco_counts[e];
    }
    for (uint16_t i = 0; i < LM_NUM_ENTITIES; ++i) {
        if (reg->entities[i].id != i || reg->entities[i].role_id >= LM_NUM_ROLES ||
            reg->entities[i].eco_id >= LM_NUM_ECOSYSTEMS) {
            bad++;
        }
    }
    *unused_roles = unused;
    *min_role_use = min_r;
    *min_eco_cnt = min_e;
    *dup_jobdesks = dups;
    *bad_entities = bad;
    return (unused == 0U && min_r >= 3U && min_e == LM_ENTITIES_PER_ECO && dups == 0U && bad == 0U);
}

const LmEcosystemSpec *lm_get_ecosystem(const LmRegistry *reg, uint8_t eco_id) {
    return &reg->ecos[eco_id % LM_NUM_ECOSYSTEMS];
}
