#include "registry.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *kEdgeNames[6] = {
    "no_process_route",
    "septic_route",
    "drain_link",
    "water_contamination",
    "crew_dispatch",
    "capacity_conflict"
};

static const char *kFamilyNames[CL_NUM_FAMILIES] = {
    "ToiletSteward", "LatrineAttendant", "SepticDriver", "VacuumCarter",
    "ManualEmptier", "TransferOperator", "SludgeProcessor", "DrainageCrew",
    "CulvertCleaner", "PumpTechnician", "FloodWatcher", "KioskOperator",
    "StandpipeClerk", "CisternKeeper", "QualityAnalyst", "PathogenMonitor",
    "HealthWorker", "DepotDispatcher", "PipeRepairer", "TariffCollector",
    "VoucherClerk", "CommitteeLead"
};

static const char *kRoleVerbs[CL_ROLES_PER_FAMILY] = {
    "inspect", "desludge", "haul", "transfer", "treat",
    "dewater", "clear", "pump", "monitor", "sample",
    "dispense", "chlorinate", "repair", "collect", "audit"
};

static const char *kEcoNames[CL_NUM_ECOSYSTEMS] = {
    "SharedToilets", "SepticFleets", "DrainChannels", "WaterKiosks",
    "PitLatrines", "TransferStations", "SludgeTreatmentPlants", "CompostPits",
    "GreywaterTraps", "StormCulverts", "RetentionPonds", "PumpStations",
    "Standpipes", "RainwaterCisterns", "HandwashStations", "SoapDepots",
    "WaterQualityLabs", "PathogenMonitors", "HealthOutposts", "DesludgingDepots",
    "VacuumCarts", "ManualEmptiers", "DrainageCrews", "PipeRepairTeams",
    "FloodWatchers", "CommunityCommittees", "TariffCollectors", "VoucherDesks",
    "MaintenanceYards", "SludgeDryingBeds"
};

static const int kEcoClusters[CL_NUM_ECOSYSTEMS] = {
    0, 1, 2, 3, /* SharedToilets->0 (dense), SepticFleets->1 (dense), DrainChannels->2 (lowland), WaterKiosks->3 (lowland) */
    0, 4, 4, 5, /* PitLatrines->0, TransferStations->4, SludgeTreatmentPlants->4, CompostPits->5 */
    2, 2, 3, 3, /* GreywaterTraps->2, StormCulverts->2, RetentionPonds->3, PumpStations->3 */
    6, 6, 0, 6, /* Standpipes->6, RainwaterCisterns->6, HandwashStations->0, SoapDepots->6 */
    7, 7, 7, 5, /* WaterQualityLabs->7, PathogenMonitors->7, HealthOutposts->7, DesludgingDepots->5 */
    1, 1, 8, 8, /* VacuumCarts->1, ManualEmptiers->1, DrainageCrews->8, PipeRepairTeams->8 */
    8, 9, 9, 9, /* FloodWatchers->8, CommunityCommittees->9, TariffCollectors->9, VoucherDesks->9 */
    5, 4        /* MaintenanceYards->5, SludgeDryingBeds->4 */
};

/* Category: 0=SanitationSeptic, 1=FleetTreatment, 2=DrainageFlood, 3=WaterHygiene, 4=LabGovernance */
static const uint8_t kEcoCategories[CL_NUM_ECOSYSTEMS] = {
    0, 1, 2, 3,
    0, 1, 1, 1,
    2, 2, 2, 2,
    3, 3, 3, 3,
    4, 4, 4, 1,
    1, 1, 2, 2,
    4, 4, 4, 4,
    1, 1
};

const char *cl_edge_kind_name(cl_edge_kind_t k) {
    return kEdgeNames[(int)k];
}

void cl_build_registry(cl_registry_t *reg) {
    memset(reg, 0, sizeof(*reg));

    for (int f = 0; f < CL_NUM_FAMILIES; ++f) {
        for (int r = 0; r < CL_ROLES_PER_FAMILY; ++r) {
            int id = f * CL_ROLES_PER_FAMILY + r;
            cl_role_t *role = &reg->roles[id];
            role->id = id;
            snprintf(role->code, sizeof(role->code), "ROLE_%03d", id);
            role->family_id = f;
            snprintf(role->family_name, sizeof(role->family_name), "%s", kFamilyNames[f]);
            snprintf(role->name, sizeof(role->name), "%s_%s_%02d", kFamilyNames[f], kRoleVerbs[r], r + 1);
            snprintf(role->jobdesk, sizeof(role->jobdesk), "Execute %s workflow for %s unit #%02d", kRoleVerbs[r], kFamilyNames[f], r + 1);
            snprintf(role->authorization, sizeof(role->authorization), "AUTH_%s_L%d", kFamilyNames[f], (r % 3) + 1);
            snprintf(role->action, sizeof(role->action), "%s", kRoleVerbs[r]);
        }
    }

    for (int e = 0; e < CL_NUM_ECOSYSTEMS; ++e) {
        cl_ecosystem_meta_t *meta = &reg->ecosystems[e];
        meta->id = e;
        snprintf(meta->name, sizeof(meta->name), "%s", kEcoNames[e]);
        meta->cluster_id = kEcoClusters[e];
        meta->category = kEcoCategories[e];
        meta->base_septic_cap = 32 + (e % 7) * 4 + (kEcoClusters[e] % 4) * 3;
        meta->base_drain_cap = 26 + (e % 5) * 4 + (kEcoClusters[e] % 3) * 3;
        meta->base_water_stock = 24 + (e % 6) * 4 + (kEcoClusters[e] % 3) * 2;
        meta->base_crew_slots = 18 + (e % 5) * 3 + (kEcoClusters[e] % 4) * 2;
    }

    for (int i = 0; i < CL_NUM_ENTITIES; ++i) {
        int eco_id = i / CL_ENTITIES_PER_ECO;
        int local_idx = i % CL_ENTITIES_PER_ECO;
        int role_id = i % CL_NUM_ROLES;
        int cl_id = reg->ecosystems[eco_id].cluster_id;

        cl_entity_t *ent = &reg->entities[i];
        ent->id = i;
        snprintf(ent->code, sizeof(ent->code), "ENT_%04d", i);
        ent->role_id = role_id;
        ent->ecosystem_id = eco_id;
        ent->cluster_id = cl_id;
        ent->septic_load_init = (double)reg->ecosystems[eco_id].base_septic_cap * (0.35 + 0.015 * (double)(local_idx % 11));
        ent->drain_cap = (double)reg->ecosystems[eco_id].base_drain_cap * (0.82 + 0.014 * (double)((local_idx + 2) % 13));
        ent->water_quality = 0.72 + 0.02 * (double)((i + eco_id) % 12);
        ent->flood_elev = (cl_id == 2 || cl_id == 3) ? (0.30 + 0.02 * (double)(local_idx % 7)) : (0.75 + 0.02 * (double)(local_idx % 7));
        ent->alley_density = (cl_id == 0 || cl_id == 1) ? (0.85 + 0.01 * (double)(local_idx % 9)) : (0.40 + 0.03 * (double)(local_idx % 9));

        reg->role_counts[role_id]++;
        reg->eco_counts[eco_id]++;
    }

    for (int u = 0; u < CL_NUM_ECOSYSTEMS; ++u) {
        for (int v = 0; v < CL_NUM_ECOSYSTEMS; ++v) {
            if (u == v) {
                reg->eco_graph[u * CL_NUM_ECOSYSTEMS + v] = CL_EDGE_CAPACITY_CONFLICT;
                continue;
            }
            uint8_t cu = reg->ecosystems[u].category;
            uint8_t cv = reg->ecosystems[v].category;
            int clu = reg->ecosystems[u].cluster_id;
            int clv = reg->ecosystems[v].cluster_id;

            cl_edge_kind_t kind = CL_EDGE_NO_PROCESS_ROUTE;
            if (cu == 0 && cv == 1) {
                kind = CL_EDGE_SEPTIC_ROUTE;
            } else if (cu == 2 && (cv == 2 || cv == 4)) {
                kind = CL_EDGE_DRAIN_LINK;
            } else if (cu == 2 && cv == 3) {
                kind = CL_EDGE_WATER_CONTAMINATION;
            } else if ((cu == 1 || cu == 4) && (cv == 0 || cv == 2)) {
                kind = CL_EDGE_CREW_DISPATCH;
            } else if (clu == clv) {
                kind = CL_EDGE_CAPACITY_CONFLICT;
            }
            reg->eco_graph[u * CL_NUM_ECOSYSTEMS + v] = kind;
        }
    }
}
