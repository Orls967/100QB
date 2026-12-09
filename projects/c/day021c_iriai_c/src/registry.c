#include "registry.h"
#include <stdio.h>
#include <string.h>

void iriai_build_registry(IriaiRegistry* reg) {
    memset(reg, 0, sizeof(*reg));

    const char* fam_codes[IRIAI_NUM_FAMILIES] = {
        "VFOR", "FWPL", "BAMB", "WHED", "COPP", "SAPL", "SEED", "FDEP",
        "CHAR", "STOV", "TRAL", "CHKP", "RANG", "TOWR", "COUC", "PERM",
        "LEDGR", "FINE", "HEAR", "OVEN", "REPL", "DISP"
    };
    const char* fam_groups[IRIAI_NUM_FAMILIES] = {
        "forest", "forest", "forest", "forest", "forest", "replant", "replant", "depot",
        "depot", "depot", "patrol", "patrol", "patrol", "patrol", "govern", "govern",
        "govern", "govern", "hearth", "hearth", "replant", "govern"
    };
    const char* actions[15] = {
        "harvest", "replant", "patrol", "allocate", "monitor",
        "protect", "inspect", "supply", "kiln", "permit",
        "fine", "mediate", "nurture", "firebreak", "audit"
    };

    for (int f = 0; f < IRIAI_NUM_FAMILIES; ++f) {
        for (int r = 0; r < IRIAI_ROLES_PER_FAM; ++r) {
            int id = f * IRIAI_ROLES_PER_FAM + r;
            IriaiRole* role = &reg->roles[id];
            role->id = id;
            role->family_id = f;
            snprintf(role->code, sizeof(role->code), "ROLE_%03d", id);
            snprintf(role->name, sizeof(role->name), "%s_%s_%02d", fam_codes[f], actions[(f + r) % 15], r);
            snprintf(role->jobdesk, sizeof(role->jobdesk), "Execute %s in %s", actions[(f + r) % 15], fam_groups[f]);
            snprintf(role->auth, sizeof(role->auth), "AUTH_%s", fam_codes[f]);
        }
    }

    static const char* eco_names[IRIAI_NUM_ECOSYSTEMS] = {
        "VillageForests", "FirewoodPlots", "BambooGroves", "WaterheadForests", "CoppiceBlocks",
        "SaplingNurseries", "SeedBanks", "FuelwoodDepots", "CharcoalKilns", "StoveWorkshops",
        "ForestTrails", "TimberCheckpoints", "RangerOutposts", "WatchTowers", "VillageCouncils",
        "PermitDesks", "QuotaLedgers", "FineOffices", "HouseholdHearths", "BakeryOvens",
        "BathhouseBoilers", "ForageEdges", "WatershedSprings", "SoilBuffers", "FirebreakLines",
        "PestScouts", "CanopyMonitors", "BoundaryMarkers", "DisputeBoards", "ReplantCrews"
    };
    static const char* eco_sectors[IRIAI_NUM_ECOSYSTEMS] = {
        "forest", "forest", "forest", "forest", "forest",
        "replant", "replant", "depot", "depot", "depot",
        "patrol", "patrol", "patrol", "patrol", "govern",
        "govern", "govern", "govern", "hearth", "hearth",
        "hearth", "forest", "forest", "forest", "replant",
        "replant", "replant", "patrol", "govern", "replant"
    };
    static const char* eco_dists[IRIAI_NUM_ECOSYSTEMS] = {
        "gamma", "gamma", "gamma", "beta", "gamma",
        "beta", "beta", "poisson", "gamma", "categorical",
        "weibull", "poisson", "gamma", "weibull", "categorical",
        "poisson", "categorical", "poisson", "poisson", "poisson",
        "poisson", "beta", "beta", "beta", "weibull",
        "poisson", "beta", "weibull", "categorical", "gamma"
    };

    for (int e = 0; e < IRIAI_NUM_ECOSYSTEMS; ++e) {
        double cap = 44.0 + (double)((e * 7) % 19) * 3.9;
        double prisk = 0.07 + (double)((e * 5) % 13) * 0.016;
        double peff = 0.26 + (double)((e * 3) % 11) * 0.042;
        double bench = 118.0 + (double)e * 15.8 + cap * 0.58;
        reg->ecosystems[e] = (IriaiEcosystem){
            e, eco_names[e], eco_sectors[e], eco_dists[e], cap, prisk, peff, bench
        };
    }

    for (int i = 0; i < IRIAI_NUM_ENTITIES; ++i) {
        int eco_id = i / IRIAI_ENTITIES_PER_ECO;
        int local = i % IRIAI_ENTITIES_PER_ECO;
        int role_id = (i < IRIAI_NUM_ROLES * 3) ? (i % IRIAI_NUM_ROLES) : ((i * 7 + eco_id * 3) % IRIAI_NUM_ROLES);
        int cluster_id = (local + eco_id * 3) % IRIAI_NUM_CLUSTERS;
        int is_small = (eco_id == 18) || (cluster_id < 4 && local % 2 == 0);

        const IriaiEcosystem* eco = &reg->ecosystems[eco_id];
        double wcap = eco->base_wood_cap * (0.80 + (double)(local % 7) * 0.07);
        double prisk = eco->base_poach_risk * (0.85 + (double)cluster_id * 0.04);
        double peff = eco->base_patrol_eff * (0.90 + (double)(local % 5) * 0.05);

        IriaiEntity* ent = &reg->entities[i];
        ent->id = i;
        snprintf(ent->code, sizeof(ent->code), "ENT_%04d", i);
        ent->role_id = role_id;
        ent->eco_id = eco_id;
        ent->cluster_id = cluster_id;
        ent->is_small_hearth = is_small;
        ent->wood_cap = wcap;
        ent->poach_risk = prisk;
        ent->patrol_eff = peff;

        reg->role_usage[role_id]++;
        reg->ent_eco[i] = (uint8_t)eco_id;
        reg->ent_cluster[i] = (uint8_t)cluster_id;

        uint8_t sec = 0;
        if (strcmp(eco->sector, "forest") == 0) sec = 0;
        else if (strcmp(eco->sector, "depot") == 0) sec = 1;
        else if (strcmp(eco->sector, "hearth") == 0) sec = 2;
        else if (strcmp(eco->sector, "patrol") == 0) sec = 3;
        else if (strcmp(eco->sector, "replant") == 0) sec = 4;
        else sec = 5; // govern

        reg->ent_sector[i] = sec;
        reg->ent_wood_cap[i] = wcap;
        reg->ent_poach_risk[i] = prisk;
    }

    for (int i = 0; i < IRIAI_NUM_ENTITIES; ++i) {
        uint8_t si = reg->ent_sector[i];
        uint8_t ci = reg->ent_cluster[i];
        for (int j = 0; j < IRIAI_NUM_ENTITIES; ++j) {
            if (i == j) continue;
            uint8_t sj = reg->ent_sector[j];
            uint8_t cj = reg->ent_cluster[j];
            uint8_t rk = IRIAI_ROUTE_NONE;
            if ((si == 0 && sj == 1) || (si == 1 && sj == 2)) {
                rk = IRIAI_ROUTE_HARVEST_QUOTA;
            } else if ((si == 3 && (sj == 0 || sj == 5)) || (si == 5 && sj == 3 && ci == cj)) {
                rk = IRIAI_ROUTE_PATROL;
            } else if ((si == 4 && sj == 0) || (si == 0 && sj == 4 && ci == cj)) {
                rk = IRIAI_ROUTE_REPLANT;
            } else if (si == 0 && sj == 0 && ci == cj) {
                rk = IRIAI_ROUTE_WATERSHED;
            } else if (si == 2 && sj == 0 && ci == cj) {
                rk = IRIAI_ROUTE_POACHING;
            }
            reg->route_matrix[i * IRIAI_NUM_ENTITIES + j] = rk;
        }
    }
}
