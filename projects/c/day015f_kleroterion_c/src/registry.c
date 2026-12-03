#include "registry.h"
#include <stdio.h>
#include <string.h>

static const char *ECO_NAMES[KL_NUM_ECOSYSTEMS] = {
    "E00_BloodBanks",         "E01_KidneyPools",       "E02_LiverPools",
    "E03_CornealBanks",       "E04_PlasmaHubs",        "E05_PlateletPools",
    "E06_MarrowRegistries",   "E07_TissueVaults",      "E08_CryoStorageUnits",
    "E09_CrossmatchLabs",     "E10_TypingCenters",     "E11_AllocationDesks",
    "E12_DispatchCenters",    "E13_CourierFleets",     "E14_ColdChainHubs",
    "E15_RegionalClusters",   "E16_BufferDepots",      "E17_RecipientQueues",
    "E18_TriageNodes",        "E19_IntakeStations",    "E20_PreservationBays",
    "E21_RouteSchedulers",    "E22_BackupCorridors",   "E23_AuditLedgers",
    "E24_PriorityBoards",     "E25_SurgePools",        "E26_LongHaulRelays",
    "E27_LocalTransferNodes", "E28_QualityCheckpoints","E29_ArchiveRegistries"
};

static const char *FAMILY_NAMES[KL_NUM_FAMILIES] = {
    "SourceIntake",       "RecipientQueue",     "CrossmatchUnit",
    "TypingEvaluator",    "IschemiaMonitor",    "RouteDispatcher",
    "HubCoordinator",     "ColdChainKeeper",    "AllocationClerk",
    "PriorityScheduler",  "BufferManager",      "CorridorOperator",
    "CourierController",  "TriageAnalyst",      "PreservationTech",
    "QualityInspector",   "SurgeAllocator",     "RelayOperator",
    "LocalTransferAgent", "WaitlistAuditor",    "BackupPoolKeeper",
    "LedgerVerifier"
};

static const char *CLUSTER_NAMES[KL_NUM_CLUSTERS] = {
    "C00_NorthCore",  "C01_CentralHub", "C02_EastRing",   "C03_WestRing",
    "C04_SouthCore",  "C05_MidDelta",   "C06_HighRidge",  "C07_BayLink",
    "C08_FarNorth",   "C09_FarEast",    "C10_FarSouth",   "C11_FarWest"
};

const char *kl_eco_name(int eco_id) {
    if (eco_id < 0 || eco_id >= KL_NUM_ECOSYSTEMS) return "E_INVALID";
    return ECO_NAMES[eco_id];
}

const char *kl_family_name(int family_id) {
    if (family_id < 0 || family_id >= KL_NUM_FAMILIES) return "FamilyInvalid";
    return FAMILY_NAMES[family_id];
}

const char *kl_cluster_name(int cluster_id) {
    if (cluster_id < 0 || cluster_id >= KL_NUM_CLUSTERS) return "C_INVALID";
    return CLUSTER_NAMES[cluster_id];
}

void kl_registry_init(kl_registry_t *reg) {
    memset(reg, 0, sizeof(*reg));

    for (int f = 0; f < KL_NUM_FAMILIES; f++) {
        kl_bipartite_side_t side = (f % 2 == 0) ? KL_BIPARTITE_SOURCE : KL_BIPARTITE_RECIPIENT;
        uint32_t base_act = (side == KL_BIPARTITE_SOURCE)
                                ? (KL_ACT_OFFER | KL_ACT_DISPATCH | KL_ACT_CROSSMATCH)
                                : (KL_ACT_RECEIVE | KL_ACT_ALLOCATE | KL_ACT_AUDIT);
        for (int t = 0; t < KL_ROLES_PER_FAMILY; t++) {
            int rid = f * KL_ROLES_PER_FAMILY + t;
            kl_role_t *r = &reg->roles[rid];
            r->id = rid;
            r->family = f;
            r->tier = t;
            r->side = side;
            r->auth_cap_u = 40 + f * 3 + t * 5;
            r->action_mask = base_act | ((t >= 7) ? KL_ACT_RESERVE : 0u);
            snprintf(r->code, sizeof(r->code), "R%03d", rid);
            snprintf(r->name, sizeof(r->name), "%s_T%02d", FAMILY_NAMES[f], t);
            snprintf(r->jobdesk, sizeof(r->jobdesk),
                     "Synthetic %s tier-%02d (%s) allocation cap=%d mask=0x%02x",
                     FAMILY_NAMES[f], t,
                     (side == KL_BIPARTITE_SOURCE) ? "SRC" : "RCV",
                     r->auth_cap_u, r->action_mask);
        }
    }

    for (int c1 = 0; c1 < KL_NUM_CLUSTERS; c1++) {
        for (int c2 = 0; c2 < KL_NUM_CLUSTERS; c2++) {
            if (c1 == c2) {
                reg->cluster_dist_su[c1][c2] = 6;
            } else {
                int ring_d = (c1 > c2) ? (c1 - c2) : (c2 - c1);
                int far_pen = ((c1 >= 8) ? 24 : 0) + ((c2 >= 8) ? 24 : 0);
                reg->cluster_dist_su[c1][c2] = 10 + (ring_d * 5) + far_pen;
                if (reg->cluster_dist_su[c1][c2] > 95) {
                    reg->cluster_dist_su[c1][c2] = 95;
                }
            }
        }
    }

    for (int h1 = 0; h1 < KL_NUM_HUBS; h1++) {
        for (int h2 = 0; h2 < KL_NUM_HUBS; h2++) {
            int hd = (h1 > h2) ? (h1 - h2) : (h2 - h1);
            reg->hub_dist_su[h1][h2] = (h1 == h2) ? 4 : (12 + hd * 8);
        }
    }

    for (int i = 0; i < KL_NUM_ENTITIES; i++) {
        kl_entity_t *e = &reg->entities[i];
        e->id = i;
        snprintf(e->code, sizeof(e->code), "ENT_%04d", i);
        int rid = i % KL_NUM_ROLES;
        int eid = i / KL_ENTITIES_PER_ECO;
        e->role_id = rid;
        e->eco_id = eid;
        e->side = reg->roles[rid].side;
        e->cluster_id = (i * 7 + eid * 3) % KL_NUM_CLUSTERS;
        e->hub_id = e->cluster_id % KL_NUM_HUBS;
        e->syn_class = (i + eid) % 4;
        e->base_supply_u = (e->side == KL_BIPARTITE_SOURCE) ? (24 + (i % 13) * 2) : 0;
        e->base_demand_u = (e->side == KL_BIPARTITE_RECIPIENT) ? (22 + (i % 11) * 2) : 0;

        reg->role_usage[rid]++;
        reg->eco_usage[eid]++;
        if (e->side == KL_BIPARTITE_SOURCE) {
            reg->source_count++;
        } else {
            reg->recipient_count++;
        }
    }
}

int kl_registry_audit(const kl_registry_t *reg, int *unused_roles, int *min_role_use,
                      int *eco_min, int *dup_jobdesks) {
    int unused = 0;
    int min_r = KL_NUM_ENTITIES;
    for (int r = 0; r < KL_NUM_ROLES; r++) {
        if (reg->role_usage[r] == 0) unused++;
        if (reg->role_usage[r] < min_r) min_r = reg->role_usage[r];
    }

    int min_e = KL_NUM_ENTITIES;
    for (int e = 0; e < KL_NUM_ECOSYSTEMS; e++) {
        if (reg->eco_usage[e] < min_e) min_e = reg->eco_usage[e];
    }

    int dups = 0;
    for (int i = 0; i < KL_NUM_ROLES; i++) {
        for (int j = i + 1; j < KL_NUM_ROLES; j++) {
            if (strcmp(reg->roles[i].jobdesk, reg->roles[j].jobdesk) == 0) {
                dups++;
            }
        }
    }

    if (unused_roles) *unused_roles = unused;
    if (min_role_use) *min_role_use = min_r;
    if (eco_min) *eco_min = min_e;
    if (dup_jobdesks) *dup_jobdesks = dups;

    return (unused == 0 && min_r >= 3 && min_e == KL_ENTITIES_PER_ECO && dups == 0 &&
            reg->source_count == 510 && reg->recipient_count == 510)
               ? 1
               : 0;
}
