#include "registry.hpp"
#include <cstdio>

namespace allmend {

Registry build_registry() {
    Registry reg;
    reg.families.reserve(NUM_FAMILIES);
    reg.roles.reserve(NUM_ROLES);
    reg.ecosystems.reserve(NUM_ECOSYSTEMS);
    reg.entities.reserve(NUM_ENTITIES);
    reg.role_usage.assign(NUM_ROLES, 0);

    reg.ent_eco.resize(NUM_ENTITIES);
    reg.ent_cluster.resize(NUM_ENTITIES);
    reg.ent_sector.resize(NUM_ENTITIES);
    reg.ent_small_flock.resize(NUM_ENTITIES);
    reg.ent_forage_cap.resize(NUM_ENTITIES);
    reg.ent_trample_sens.resize(NUM_ENTITIES);
    reg.route_matrix.resize(NUM_ENTITIES * NUM_ENTITIES, 0);

    const char* fam_codes[NUM_FAMILIES] = {
        "SUMP", "ALPM", "REST", "WINT", "WATR", "SPRG", "TRGH", "SALT",
        "BORD", "FENC", "GATE", "TRAL", "WARD", "RANG", "HERD", "GOAT",
        "COOP", "HAYB", "FODD", "SOIL", "COUC", "MEDI"
    };
    const char* fam_groups[NUM_FAMILIES] = {
        "pasture", "pasture", "pasture", "pasture", "water", "water", "water", "pasture",
        "border", "border", "border", "border", "patrol", "patrol", "herd", "herd",
        "herd", "fodder", "fodder", "monitor", "govern", "govern"
    };
    const char* actions[15] = {
        "graze", "rotate", "water", "patrol", "rest",
        "fence", "audit", "herd", "store", "inspect",
        "fine", "mediate", "scout", "monitor", "allocate"
    };

    for (int f = 0; f < NUM_FAMILIES; ++f) {
        reg.families.push_back({f, fam_codes[f], fam_groups[f], 1 + (f % 3)});
        for (int r = 0; r < ROLES_PER_FAMILY; ++r) {
            int id = f * ROLES_PER_FAMILY + r;
            char cbuf[16];
            std::snprintf(cbuf, sizeof(cbuf), "ROLE_%03d", id);
            const char* act = actions[(f + r) % 15];
            reg.roles.push_back({
                id,
                cbuf,
                std::string(fam_codes[f]) + "_" + act,
                f,
                std::string("Execute ") + act + " in " + fam_groups[f],
                std::string("AUTH_") + fam_codes[f],
                act
            });
        }
    }

    struct EcoDef {
        const char* name;
        const char* sector;
        const char* dist;
    };
    const EcoDef eco_defs[NUM_ECOSYSTEMS] = {
        {"SummerPastures", "pasture", "gamma"},
        {"WinterPens", "pasture", "weibull"},
        {"WaterPoints", "water", "weibull"},
        {"BorderTracks", "border", "poisson"},
        {"AlpineMeadows", "pasture", "gamma"},
        {"HayBarns", "fodder", "gamma"},
        {"SaltLicks", "pasture", "categorical"},
        {"RestPaddocks", "pasture", "gamma"},
        {"SpringBrooks", "water", "weibull"},
        {"TroughStations", "water", "poisson"},
        {"FenceLines", "border", "weibull"},
        {"GateCheckpoints", "border", "poisson"},
        {"ShepherdHuts", "fodder", "categorical"},
        {"DairyChalets", "fodder", "gamma"},
        {"FlockCoops", "herd", "categorical"},
        {"CattleHerds", "herd", "poisson"},
        {"GoatBands", "herd", "poisson"},
        {"PastureWardens", "patrol", "gamma"},
        {"BoundaryRangers", "patrol", "poisson"},
        {"GrazingCouncils", "govern", "categorical"},
        {"QuotaRegistries", "govern", "categorical"},
        {"FineCollectors", "govern", "poisson"},
        {"FodderDepots", "fodder", "gamma"},
        {"VetOutposts", "monitor", "weibull"},
        {"SoilMonitors", "monitor", "beta"},
        {"ForageScouts", "monitor", "beta"},
        {"WeatherPosts", "monitor", "gamma"},
        {"SnowWatchers", "monitor", "weibull"},
        {"TrailCrews", "border", "gamma"},
        {"DisputeMediators", "govern", "categorical"}
    };

    auto sector_code = [](const std::string& s) -> uint8_t {
        if (s == "pasture") return 0;
        if (s == "water") return 1;
        if (s == "herd") return 2;
        if (s == "border") return 3;
        if (s == "patrol") return 4;
        if (s == "fodder") return 5;
        if (s == "monitor") return 6;
        return 7; // govern
    };

    for (int e = 0; e < NUM_ECOSYSTEMS; ++e) {
        double cap = 45.0 + static_cast<double>((e * 7) % 19) * 3.8;
        double trm = 0.06 + static_cast<double>((e * 5) % 13) * 0.015;
        double pat = 0.28 + static_cast<double>((e * 3) % 11) * 0.04;
        double bench = 115.0 + static_cast<double>(e) * 16.4 + cap * 0.55;
        reg.ecosystems.push_back({
            e, eco_defs[e].name, eco_defs[e].sector, eco_defs[e].dist,
            cap, trm, pat, bench
        });
    }

    for (int i = 0; i < NUM_ENTITIES; ++i) {
        int eco_id = i / ENTITIES_PER_ECO;
        int local_idx = i % ENTITIES_PER_ECO;
        int role_id = (i < NUM_ROLES * 3) ? (i % NUM_ROLES) : ((i * 7 + eco_id * 3) % NUM_ROLES);
        int cluster_id = (local_idx + eco_id * 3) % NUM_CLUSTERS;
        bool is_small = (eco_id == 14 || eco_id == 16) || (cluster_id < 4 && local_idx % 2 == 1);

        const auto& eco = reg.ecosystems[static_cast<size_t>(eco_id)];
        double fcap = eco.base_forage_cap * (0.80 + static_cast<double>(local_idx % 7) * 0.07);
        double tsens = eco.base_trample_rate * (0.85 + static_cast<double>(cluster_id) * 0.04);
        double ppow = eco.base_patrol_power * (0.90 + static_cast<double>(local_idx % 5) * 0.05);

        char ecode[16];
        std::snprintf(ecode, sizeof(ecode), "ENT_%04d", i);
        reg.entities.push_back({
            i, ecode, role_id, eco_id, cluster_id, is_small, fcap, tsens, ppow
        });
        reg.role_usage[static_cast<size_t>(role_id)]++;
        reg.ent_eco[static_cast<size_t>(i)] = static_cast<uint8_t>(eco_id);
        reg.ent_cluster[static_cast<size_t>(i)] = static_cast<uint8_t>(cluster_id);
        reg.ent_sector[static_cast<size_t>(i)] = sector_code(eco.sector);
        reg.ent_small_flock[static_cast<size_t>(i)] = is_small ? 1 : 0;
        reg.ent_forage_cap[static_cast<size_t>(i)] = fcap;
        reg.ent_trample_sens[static_cast<size_t>(i)] = tsens;
    }

    // Explicit directed commons graph (non-hash topology)
    for (int i = 0; i < NUM_ENTITIES; ++i) {
        uint8_t si = reg.ent_sector[static_cast<size_t>(i)];
        uint8_t ci = reg.ent_cluster[static_cast<size_t>(i)];
        for (int j = 0; j < NUM_ENTITIES; ++j) {
            if (i == j) continue;
            uint8_t sj = reg.ent_sector[static_cast<size_t>(j)];
            uint8_t cj = reg.ent_cluster[static_cast<size_t>(j)];
            RouteKind rk = RouteKind::NoProcessRoute;
            if ((si == 2 && sj == 0) || (si == 0 && sj == 2 && ci == cj)) {
                rk = RouteKind::RotationLink;
            } else if ((si == 1 && (sj == 0 || sj == 2)) || (si == 2 && sj == 1 && ci == cj)) {
                rk = RouteKind::WaterAccess;
            } else if ((si == 2 && sj == 3) || (si == 3 && sj == 0 && ci == cj)) {
                rk = RouteKind::BorderTrespass;
            } else if ((si == 4 && (sj == 3 || sj == 7)) || (si == 6 && sj == 4 && ci == cj)) {
                rk = RouteKind::PatrolDispatch;
            } else if (si == sj && ci == cj && si != 6) {
                rk = RouteKind::ForageConflict;
            }
            reg.route_matrix[static_cast<size_t>(i) * NUM_ENTITIES + static_cast<size_t>(j)] =
                static_cast<uint8_t>(rk);
        }
    }
    return reg;
}

} // namespace allmend
