#include "registry.h"
#include "rng.h"

#include <stdio.h>
#include <string.h>

static const HsEcosystemSpec HS_ECO_TABLE[HS_NUM_ECOSYSTEMS] = {
    {0, "E00", "ContainerPorts", "container_crane_bp", 1, 6800, 180, 120, 84, 2100, 5200, 7400},
    {1, "E01", "BulkTerminals", "bulk_conveyor_bp", 0, 7200, 210, 140, 92, 1800, 4800, 7100},
    {2, "E02", "FerryLines", "ferry_ontime_bp", 2, 4200, 90, 80, 78, 900, 3900, 8600},
    {3, "E03", "FishingHarbors", "fish_cold_bp", 2, 3600, 150, 110, 66, 1200, 3400, 7900},
    {4, "E04", "CruiseTerminals", "cruise_window_bp", 0, 6400, 110, 95, 74, 1500, 6100, 8100},
    {5, "E05", "RoRoVehicleTerminals", "roro_ramp_bp", 1, 5600, 130, 100, 80, 1650, 5000, 7600},
    {6, "E06", "TankerBerths", "tanker_safety_bp", 2, 7600, 160, 180, 70, 2400, 6500, 6900},
    {7, "E07", "ShipyardDocks", "shipyard_bay_bp", 0, 6200, 240, 210, 58, 1100, 5900, 6200},
    {8, "E08", "TugAndPilotage", "tug_dispatch_bp", 2, 3400, 80, 70, 96, 800, 4300, 8800},
    {9, "E09", "InlandWaterways", "inland_lock_bp", 1, 4400, 190, 160, 72, 1950, 4100, 7000},
    {10, "E10", "RiverBargeLines", "barge_convoy_bp", 1, 3900, 170, 145, 88, 1700, 3600, 7300},
    {11, "E11", "OffshoreSupplyBases", "osv_turn_bp", 2, 5400, 140, 155, 76, 1400, 5400, 7700},
    {12, "E12", "IcebreakerRoutes", "ice_escort_bp", 2, 6100, 220, 260, 60, 2200, 6200, 6100},
    {13, "E13", "LighterageAnchorages", "anchor_bunch_bp", 1, 5800, 200, 170, 90, 2600, 4500, 6600},
    {14, "E14", "CustomsInspectionYards", "customs_clear_bp", 1, 4800, 135, 190, 75, 1300, 4700, 7200},
    {15, "E15", "ColdStorageQuays", "cold_quay_bp", 2, 5100, 155, 115, 73, 1450, 5300, 7800},
    {16, "E16", "HinterlandRailLinks", "rail_slot_bp", 1, 4600, 120, 105, 86, 1550, 4400, 7500},
    {17, "E17", "TruckGateComplexes", "gate_turn_bp", 0, 4100, 145, 125, 94, 1600, 4200, 7400},
    {18, "E18", "BunkeringStations", "bunker_flow_bp", 1, 5300, 125, 135, 82, 1350, 5600, 7950},
    {19, "E19", "SmallCraftMarinas", "marina_moor_bp", 0, 2800, 100, 90, 98, 950, 3200, 8400}
};

static const char *HS_FAMILIES[HS_NUM_FAMILIES] = {
    "PerencanaDermaga", "PanduPelabuhan", "KoordinatorTunda", "OperatorCrane",
    "PetugasGerbang", "InspekturKapal", "PengaturJangkar", "PengawasAlur",
    "PenjadwalSlot", "PengelolaBunker", "PetugasBeaCukai", "OperatorTongkang",
    "KoordinatorRelPelabuhan", "PengelolaPendingin", "PengawasPasangSurut", "PengelolaGalangan",
    "PenjagaPemecahEs", "PenghitungDemurrage", "PengaturMuatanCurah", "KoordinatorFeri",
    "PengelolaMarina", "AuditorPelabuhan"
};

static const char *HS_TIERS[HS_ROLES_PER_FAMILY] = {
    "Utama", "Senior", "Operasional", "Madya", "Lapangan",
    "ShiftA", "ShiftB", "Koordinasi", "Analis", "Audit"
};

void hs_registry_init(HsRegistry *reg, uint64_t master_seed) {
    memset(reg, 0, sizeof(*reg));
    for (uint8_t e = 0; e < HS_NUM_ECOSYSTEMS; ++e) {
        reg->ecos[e] = HS_ECO_TABLE[e];
    }

    for (uint16_t r = 0; r < HS_NUM_ROLES; ++r) {
        uint8_t fam = (uint8_t)(r / HS_ROLES_PER_FAMILY);
        uint8_t tier = (uint8_t)(r % HS_ROLES_PER_FAMILY);
        HsRoleSpec *rs = &reg->roles[r];
        rs->id = r;
        rs->family_id = fam;
        rs->tier = tier;
        snprintf(rs->code, sizeof(rs->code), "R%03u", (unsigned)r);
        snprintf(rs->name, sizeof(rs->name), "%s_%s", HS_FAMILIES[fam], HS_TIERS[tier]);
        snprintf(rs->jobdesk, sizeof(rs->jobdesk),
                 "F%02u-T%u: kelola slot dermaga %s jenjang %s",
                 (unsigned)fam, (unsigned)tier, HS_FAMILIES[fam], HS_TIERS[tier]);
        rs->auth_cap_u = (uint16_t)(40U + (uint16_t)(9U - tier) * 8U + (uint16_t)(fam % 5U) * 4U);
        rs->action_mask = HS_ACT_OFFER | HS_ACT_BERTH | HS_ACT_QUEUE;
        if (tier < 5U) rs->action_mask |= HS_ACT_DIVERT;
        if (fam == 1U || fam == 7U) rs->action_mask |= HS_ACT_PILOT;
        if (fam == 2U || fam == 16U) rs->action_mask |= HS_ACT_TUG;
        if (fam == 5U || fam == 10U || fam == 21U) rs->action_mask |= HS_ACT_INSPECT;
    }

    for (uint16_t e = 0; e < HS_NUM_ENTITIES; ++e) {
        HsEntity *ent = &reg->entities[e];
        uint8_t eco_id = (uint8_t)(e / HS_ENTITIES_PER_ECO);
        uint16_t role_id = (uint16_t)(e % HS_NUM_ROLES);
        const HsEcosystemSpec *eco = &reg->ecos[eco_id];
        uint64_t eseed = hs_derive_seed(master_seed, (uint64_t)e, (uint64_t)eco_id + 11ULL);
        HsRng rng;
        hs_xoshiro256_init(&rng, eseed);

        ent->id = e;
        ent->eco_id = eco_id;
        ent->role_id = role_id;
        ent->basin_id = (uint8_t)((e + hs_xoshiro256_range(&rng, 6)) % 6);
        ent->vessel_cls = (uint8_t)((e + eco->priority_tier + hs_xoshiro256_range(&rng, 5)) % 5);
        ent->berth_offer_u = (int32_t)(60 + (int32_t)hs_xoshiro256_range(&rng, 68));
        ent->berth_demand_u = (int32_t)(56 + (int32_t)hs_xoshiro256_range(&rng, 72));
        ent->channel_depth_bp = (int32_t)(5000 + (2 - eco->priority_tier) * 420 +
                                          (int32_t)hs_xoshiro256_range(&rng, 3200));
        ent->crane_cap_bp = (int32_t)(4800 + (int32_t)hs_xoshiro256_range(&rng, 3600));
        ent->tug_cap_u = eco->slot_cap_u + (int32_t)hs_xoshiro256_range(&rng, 24);
        ent->tariff_ask_bp = eco->tariff_bp + (int32_t)hs_xoshiro256_range(&rng, 400);
        ent->demurrage_bp = 1200 + (int32_t)eco->priority_tier * 350 +
                            (int32_t)hs_xoshiro256_range(&rng, 900);

        reg->role_counts[role_id]++;
        reg->eco_counts[eco_id]++;
    }
}

bool hs_registry_audit(const HsRegistry *reg, uint16_t *unused_roles,
                       uint16_t *min_role_use, uint16_t *min_eco_cnt,
                       uint16_t *dup_jobdesks, uint16_t *bad_entities) {
    uint16_t unused = 0U, min_r = 65535U, min_e = 65535U, dups = 0U, bad = 0U;
    for (uint16_t r = 0; r < HS_NUM_ROLES; ++r) {
        if (reg->role_counts[r] == 0U) unused++;
        if (reg->role_counts[r] < min_r) min_r = reg->role_counts[r];
        for (uint16_t r2 = (uint16_t)(r + 1U); r2 < HS_NUM_ROLES; ++r2) {
            if (strcmp(reg->roles[r].jobdesk, reg->roles[r2].jobdesk) == 0) dups++;
        }
    }
    for (uint8_t e = 0; e < HS_NUM_ECOSYSTEMS; ++e) {
        if (reg->eco_counts[e] < min_e) min_e = reg->eco_counts[e];
    }
    for (uint16_t i = 0; i < HS_NUM_ENTITIES; ++i) {
        if (reg->entities[i].id != i || reg->entities[i].role_id >= HS_NUM_ROLES ||
            reg->entities[i].eco_id >= HS_NUM_ECOSYSTEMS) {
            bad++;
        }
    }
    *unused_roles = unused;
    *min_role_use = min_r;
    *min_eco_cnt = min_e;
    *dup_jobdesks = dups;
    *bad_entities = bad;
    return (unused == 0U && min_r >= 3U && min_e == HS_ENTITIES_PER_ECO && dups == 0U && bad == 0U);
}

const HsEcosystemSpec *hs_get_ecosystem(const HsRegistry *reg, uint8_t eco_id) {
    return &reg->ecos[eco_id % HS_NUM_ECOSYSTEMS];
}
