#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

static const BcEcosystemSpec BC_ECO_TABLE[BC_NUM_ECOSYSTEMS] = {
    {0, "E00", "OrchardBlocks", "orchard_fruitset_bp", 2, 7200, 140, 210, 86, 1800, 5100, 7800},
    {1, "E01", "WildMeadows", "meadow_nectar_bp", 1, 8400, 95, 60, 92, 1200, 3200, 8400},
    {2, "E02", "ApiaryRoutes", "route_turnaround_bp", 2, 7600, 120, 110, 88, 2400, 4900, 8000},
    {3, "E03", "GreenhouseCrops", "greenhouse_pol_bp", 2, 6900, 110, 90, 74, 950, 6200, 8200},
    {4, "E04", "BerryFields", "berry_set_bp", 2, 7100, 150, 180, 80, 1600, 5300, 7700},
    {5, "E05", "OilseedFields", "oilseed_yield_bp", 1, 6600, 170, 260, 94, 2100, 4400, 7300},
    {6, "E06", "NutOrchards", "nut_bloom_bp", 2, 6200, 160, 220, 76, 1750, 5800, 7100},
    {7, "E07", "MelonFields", "melon_visit_bp", 1, 6800, 180, 190, 82, 1500, 4700, 7400},
    {8, "E08", "SeedProductionPlots", "seed_purity_bp", 2, 7500, 130, 140, 72, 1100, 6400, 7900},
    {9, "E09", "CommunityGardens", "garden_diversity_bp", 0, 8100, 100, 75, 68, 850, 3100, 8300},
    {10, "E10", "UrbanRooftops", "rooftop_forage_bp", 0, 6400, 145, 95, 60, 1300, 5500, 6900},
    {11, "E11", "HedgerowCorridors", "corridor_link_bp", 1, 8600, 90, 80, 90, 1900, 3400, 8500},
    {12, "E12", "ForestEdges", "edge_forage_bp", 1, 7900, 105, 70, 84, 1400, 3700, 8100},
    {13, "E13", "WetlandMargins", "wetland_bloom_bp", 0, 7400, 165, 85, 70, 1250, 3600, 7500},
    {14, "E14", "MountainTerraces", "terrace_window_bp", 1, 5900, 195, 65, 64, 1650, 4800, 6700},
    {15, "E15", "FallowStrips", "fallow_bridge_bp", 0, 8300, 115, 100, 85, 1350, 2900, 8200},
    {16, "E16", "QueenRearingYards", "queen_viability_bp", 2, 7800, 125, 120, 66, 900, 6800, 8000},
    {17, "E17", "OverwinteringShelters", "winter_survival_bp", 2, 7000, 135, 105, 78, 2200, 4500, 7600},
    {18, "E18", "HoneyProcessingCenters", "extract_flow_bp", 0, 6100, 155, 115, 89, 1450, 5200, 7200},
    {19, "E19", "PesticideBufferZones", "buffer_safety_bp", 2, 7700, 120, 310, 75, 2000, 4100, 6800}
};

static const char *BC_FAMILIES[BC_NUM_FAMILIES] = {
    "PemeliharaKoloni", "PerencanaRute", "PenilaiMekar", "InspekturPenyakit",
    "KoordinatorSewa", "PetaniBlok", "PengelolaKoridor", "PenjagaPadangLiar",
    "OperatorRumahKaca", "PengawasPestisida", "PemantauFenologi", "PenghitungNektar",
    "PengelolaRatu", "PenjagaMusimDingin", "KoordinatorAngkut", "AnalisKepadatan",
    "PengelolaKebunBuah", "PetugasKarantina", "PengaturBuffer", "PenjagaLahanBera",
    "PengolahMadu", "AuditorPenyerbukan"
};

static const char *BC_TIERS[BC_ROLES_PER_FAMILY] = {
    "Utama", "Senior", "Operasional", "Madya", "Lapangan",
    "MusimA", "MusimB", "Koordinasi", "Analis", "Audit"
};

void bc_registry_init(BcRegistry *reg, uint64_t master_seed) {
    memset(reg, 0, sizeof(*reg));
    for (uint8_t e = 0; e < BC_NUM_ECOSYSTEMS; ++e) {
        reg->ecos[e] = BC_ECO_TABLE[e];
    }

    for (uint16_t r = 0; r < BC_NUM_ROLES; ++r) {
        uint8_t fam = (uint8_t)(r / BC_ROLES_PER_FAMILY);
        uint8_t tier = (uint8_t)(r % BC_ROLES_PER_FAMILY);
        BcRoleSpec *rs = &reg->roles[r];
        rs->id = r;
        rs->family_id = fam;
        rs->tier = tier;
        snprintf(rs->code, sizeof(rs->code), "R%03u", (unsigned)r);
        snprintf(rs->name, sizeof(rs->name), "%s_%s", BC_FAMILIES[fam], BC_TIERS[tier]);
        snprintf(rs->jobdesk, sizeof(rs->jobdesk),
                 "F%02u-T%u: atur penyerbukan %s jenjang %s",
                 (unsigned)fam, (unsigned)tier, BC_FAMILIES[fam], BC_TIERS[tier]);
        rs->auth_cap_u = (uint16_t)(42U + (uint16_t)(9U - tier) * 8U + (uint16_t)(fam % 5U) * 4U);
        rs->action_mask = BC_ACT_OFFER | BC_ACT_POLLINATE | BC_ACT_QUEUE;
        if (tier < 5U) rs->action_mask |= BC_ACT_RELOCATE;
        if (fam == 3U || fam == 17U || fam == 21U) rs->action_mask |= BC_ACT_INSPECT;
        if (fam == 13U || fam == 12U) rs->action_mask |= BC_ACT_SHELTER;
        if (fam == 6U || fam == 7U || fam == 19U) rs->action_mask |= BC_ACT_CORRIDOR;
    }

    for (uint16_t e = 0; e < BC_NUM_ENTITIES; ++e) {
        BcEntity *ent = &reg->entities[e];
        uint8_t eco_id = (uint8_t)(e / BC_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)(e % BC_NUM_ROLES);
        const BcEcosystemSpec *eco = &reg->ecos[eco_id];
        uint64_t eseed = bc_derive_seed(master_seed, (uint64_t)e, (uint64_t)eco_id + 17ULL);
        BcRng rng;
        bc_xoshiro256_init(&rng, eseed);

        ent->id = e;
        ent->eco_id = eco_id;
        ent->role_id = role_id;
        ent->zone_id = (uint8_t)((e + bc_xoshiro256_range(&rng, 6)) % 6);
        ent->crop_cls = (uint8_t)((e + eco->priority_tier + bc_xoshiro256_range(&rng, 5)) % 5);
        ent->service_offer_u = (int32_t)(58 + (int32_t)bc_xoshiro256_range(&rng, 66));
        ent->service_demand_u = (int32_t)(54 + (int32_t)bc_xoshiro256_range(&rng, 70));
        ent->bloom_phase_bp = (int32_t)(5200 + (2 - eco->priority_tier) * 380 +
                                        (int32_t)bc_xoshiro256_range(&rng, 3000));
        ent->forage_cap_bp = (int32_t)(4900 + (int32_t)bc_xoshiro256_range(&rng, 3500));
        ent->hive_cap_u = eco->hive_cap_u + (int32_t)bc_xoshiro256_range(&rng, 22);
        ent->lease_ask_bp = eco->lease_bp + (int32_t)bc_xoshiro256_range(&rng, 380);
        ent->nectar_value_bp = 1100 + (int32_t)eco->priority_tier * 320 +
                               (int32_t)bc_xoshiro256_range(&rng, 850);

        reg->role_counts[role_id]++;
        reg->eco_counts[eco_id]++;
    }
}

bool bc_registry_audit(const BcRegistry *reg, uint16_t *unused_roles,
                       uint16_t *min_role_use, uint16_t *min_eco_cnt,
                       uint16_t *dup_jobdesks, uint16_t *bad_entities) {
    uint16_t unused = 0U, min_r = 65535U, min_e = 65535U, dups = 0U, bad = 0U;
    for (uint16_t r = 0; r < BC_NUM_ROLES; ++r) {
        if (reg->role_counts[r] == 0U) unused++;
        if (reg->role_counts[r] < min_r) min_r = reg->role_counts[r];
        for (uint16_t r2 = (uint16_t)(r + 1U); r2 < BC_NUM_ROLES; ++r2) {
            if (strcmp(reg->roles[r].jobdesk, reg->roles[r2].jobdesk) == 0) dups++;
        }
    }
    for (uint8_t e = 0; e < BC_NUM_ECOSYSTEMS; ++e) {
        if (reg->eco_counts[e] < min_e) min_e = reg->eco_counts[e];
    }
    for (uint16_t i = 0; i < BC_NUM_ENTITIES; ++i) {
        if (reg->entities[i].id != i || reg->entities[i].role_id >= BC_NUM_ROLES ||
            reg->entities[i].eco_id >= BC_NUM_ECOSYSTEMS) {
            bad++;
        }
    }
    *unused_roles = unused;
    *min_role_use = min_r;
    *min_eco_cnt = min_e;
    *dup_jobdesks = dups;
    *bad_entities = bad;
    return (unused == 0U && min_r >= 3U && min_e == BC_ENTITIES_PER_ECO && dups == 0U && bad == 0U);
}

const BcEcosystemSpec *bc_get_ecosystem(const BcRegistry *reg, uint8_t eco_id) {
    return &reg->ecos[eco_id % BC_NUM_ECOSYSTEMS];
}
