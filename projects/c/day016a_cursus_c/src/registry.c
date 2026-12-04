#include "registry.h"
#include "rng.h"
#include <stdio.h>
#include <string.h>

static const char *ECO_NAMES[CR_NUM_ECOSYSTEMS] = {
    "E00_UrbanHubs",
    "E01_RuralRoutes",
    "E02_IslandLinks",
    "E03_ParcelLockers",
    "E04_MetroSortCenters",
    "E05_SuburbanSpokes",
    "E06_RegionalDepots",
    "E07_RelayStations",
    "E08_NightLinehaul",
    "E09_CoastalFerries",
    "E10_HighlandCouriers",
    "E11_CrossDockBays",
    "E12_DropOffCounters",
    "E13_SmartLockers",
    "E14_BulkConsolidators",
    "E15_ExpressRelays",
    "E16_OverflowBuffers",
    "E17_LastMileVans",
    "E18_BikeMessengers",
    "E19_PostalBoxes",
    "E20_TransitCorridors",
    "E21_ScheduleBoards",
    "E22_BackupSpokes",
    "E23_HandoffScanners",
    "E24_PriorityChutes",
    "E25_SurgeSortLines",
    "E26_RemoteAirstrips",
    "E27_VillageAgents",
    "E28_ReturnLockers",
    "E29_LedgerCheckpoints"
};

static const char *FAM_PREFIX[CR_NUM_FAMILIES] = {
    "OriginCounter", "IntakeKiosk", "ParcelDrop", "CollectionVan", "UrbanDispatch", "LocalSorter",
    "MetroHub", "ConsolidationBay", "CrossDock", "TrunkLinehaul", "RegionalHub",
    "RelayStation", "FerryTransfer", "NightRelay", "ScheduleGate", "CorridorSwitch",
    "RuralCarrier", "IslandCourier", "LockerBank", "SmartBox", "VillageAgent", "LastMileRider"
};

static const char *AUTH_LEVELS[4] = {
    "AUTH_INTAKE_SCAN", "AUTH_HUB_DISPATCH", "AUTH_RELAY_GATE", "AUTH_FINAL_HANDOFF"
};

static const char *ACTION_VERBS[4] = {
    "accept_and_manifest", "consolidate_and_sort", "transfer_at_relay", "deliver_or_locker_drop"
};

static cr_flow_stage_t family_stage(int32_t fam) {
    if (fam <= 5) return CR_STAGE_ORIGIN;
    if (fam <= 10) return CR_STAGE_CONSOLIDATION;
    if (fam <= 15) return CR_STAGE_RELAY;
    return CR_STAGE_HANDOFF;
}

const char *cr_ecosystem_name(int32_t eco_idx) {
    if (eco_idx < 0 || eco_idx >= CR_NUM_ECOSYSTEMS) return "E_UNKNOWN";
    return ECO_NAMES[eco_idx];
}

const char *cr_stage_name(cr_flow_stage_t st) {
    switch (st) {
    case CR_STAGE_ORIGIN: return "ORIGIN";
    case CR_STAGE_CONSOLIDATION: return "CONSOLIDATION";
    case CR_STAGE_RELAY: return "RELAY";
    case CR_STAGE_HANDOFF: return "HANDOFF";
    default: return "UNKNOWN";
    }
}

void cr_registry_init(cr_registry_t *reg, uint64_t seed) {
    memset(reg, 0, sizeof(*reg));
    cr_rng_t rng;
    cr_rng_seed(&rng, seed ^ 0x435552535553ULL);

    for (int32_t r = 0; r < CR_NUM_ROLES; ++r) {
        int32_t fam = r / CR_ROLES_PER_FAM;
        int32_t mem = r % CR_ROLES_PER_FAM;
        cr_flow_stage_t st = family_stage(fam);
        cr_role_t *role = &reg->roles[r];
        role->role_idx = r;
        role->family_idx = fam;
        role->member_idx = mem;
        role->stage = st;
        snprintf(role->id, sizeof(role->id), "R%03d", r);
        snprintf(role->family, sizeof(role->family), "F%02d", fam);
        snprintf(role->jobdesk, sizeof(role->jobdesk),
                 "%s_T%02d_%s_Slot%02d", FAM_PREFIX[fam], fam, cr_stage_name(st), mem);
        snprintf(role->authorization, sizeof(role->authorization), "%s", AUTH_LEVELS[(int)st]);
        snprintf(role->action, sizeof(role->action), "%s", ACTION_VERBS[(int)st]);
    }

    for (int32_t e = 0; e < CR_NUM_ENTITIES; ++e) {
        cr_entity_t *ent = &reg->entities[e];
        int32_t role_idx = e % CR_NUM_ROLES;
        int32_t eco_idx = e / CR_ENT_PER_ECO;
        int32_t fam = reg->roles[role_idx].family_idx;
        cr_flow_stage_t st = reg->roles[role_idx].stage;

        ent->ent_idx = e;
        ent->role_idx = role_idx;
        ent->eco_idx = eco_idx;
        ent->stage = st;
        ent->cluster_idx = (eco_idx * 3 + e) % CR_NUM_CLUSTERS;
        if (eco_idx == 1 || eco_idx == 2 || eco_idx == 9 || eco_idx == 10 || eco_idx == 26 || eco_idx == 27) {
            ent->cluster_idx = 8 + ((eco_idx + e) % 4);
        }
        ent->hub_idx = ent->cluster_idx / 2;
        ent->relay_slot = (e + fam) % 6;
        ent->capacity = 14 + (int32_t)(cr_rng_next(&rng) % 19) + (st == CR_STAGE_CONSOLIDATION ? 10 : 0);
        ent->service_rate = 0.72 + 0.45 * cr_rng_u01(&rng);
        ent->reliability = 0.80 + 0.18 * cr_rng_u01(&rng);
        snprintf(ent->id, sizeof(ent->id), "ENT_%04d", e);

        reg->role_usage[role_idx]++;
        reg->eco_counts[eco_idx]++;
        reg->stage_counts[(int)st]++;
    }
}

int cr_registry_validate(const cr_registry_t *reg, int *out_unused, int *out_min_role, int *out_dup_jobdesk, int *out_eco_min) {
    int unused = 0;
    int min_role = 999999;
    int dup = 0;
    int eco_min = 999999;

    for (int32_t r = 0; r < CR_NUM_ROLES; ++r) {
        if (reg->role_usage[r] == 0) unused++;
        if (reg->role_usage[r] < min_role) min_role = reg->role_usage[r];
        for (int32_t r2 = r + 1; r2 < CR_NUM_ROLES; ++r2) {
            if (strcmp(reg->roles[r].jobdesk, reg->roles[r2].jobdesk) == 0) dup++;
        }
    }
    for (int32_t eco = 0; eco < CR_NUM_ECOSYSTEMS; ++eco) {
        if (reg->eco_counts[eco] < eco_min) eco_min = reg->eco_counts[eco];
    }
    for (int32_t e = 0; e < CR_NUM_ENTITIES; ++e) {
        if (reg->entities[e].role_idx < 0 || reg->entities[e].role_idx >= CR_NUM_ROLES) return 0;
        if (reg->entities[e].eco_idx < 0 || reg->entities[e].eco_idx >= CR_NUM_ECOSYSTEMS) return 0;
    }
    if (out_unused) *out_unused = unused;
    if (out_min_role) *out_min_role = min_role;
    if (out_dup_jobdesk) *out_dup_jobdesk = dup;
    if (out_eco_min) *out_eco_min = eco_min;
    return (unused == 0 && min_role >= 3 && dup == 0 && eco_min == CR_ENT_PER_ECO);
}

int cr_registry_write_csv(const char *out_dir, const cr_registry_t *reg) {
    char rpath[512], epath[512];
    snprintf(rpath, sizeof(rpath), "%s/stages/registry_roles_330.csv", out_dir);
    FILE *rf = fopen(rpath, "wb");
    if (!rf) return 0;
    fprintf(rf, "role_id,family,stage,usage_count,jobdesk,authorization,action\n");
    for (int32_t r = 0; r < CR_NUM_ROLES; ++r) {
        const cr_role_t *ro = &reg->roles[r];
        fprintf(rf, "%s,%s,%s,%d,%s,%s,%s\n",
                ro->id, ro->family, cr_stage_name(ro->stage),
                reg->role_usage[r], ro->jobdesk, ro->authorization, ro->action);
    }
    fclose(rf);

    snprintf(epath, sizeof(epath), "%s/stages/registry_entities_1020.csv", out_dir);
    FILE *ef = fopen(epath, "wb");
    if (!ef) return 0;
    fprintf(ef, "entity_id,role_id,ecosystem,cluster,hub,stage,capacity,relay_slot,service_rate,reliability\n");
    for (int32_t e = 0; e < CR_NUM_ENTITIES; ++e) {
        const cr_entity_t *en = &reg->entities[e];
        fprintf(ef, "%s,%s,%s,C%02d,H%d,%s,%d,%d,%.4f,%.4f\n",
                en->id, reg->roles[en->role_idx].id, cr_ecosystem_name(en->eco_idx),
                en->cluster_idx, en->hub_idx, cr_stage_name(en->stage),
                en->capacity, en->relay_slot, en->service_rate, en->reliability);
    }
    fclose(ef);
    return 1;
}
