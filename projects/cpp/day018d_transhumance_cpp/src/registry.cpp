#include "registry.hpp"

#include <cstdio>

namespace transhumance {

const char* pair_relation_str(PairRelation r) {
    switch (r) {
        case PairRelation::SharedCorridor: return "shared_corridor";
        case PairRelation::RoadCrossing: return "road_crossing";
        case PairRelation::StructureRoute: return "structure_route";
        case PairRelation::HabitatLink: return "habitat_link";
        case PairRelation::TrafficBarrier: return "traffic_barrier";
        default: return "no_process_route";
    }
}

static const char* ECOSYSTEM_NAMES[NUM_ECOSYSTEMS] = {
    "ForestCorridors",     "RiverBanks",          "RoadCrossings",       "FarmEdges",
    "WildlifeBridges",     "UnderpassCulverts",   "RoadFences",          "TrafficLanes",
    "SpeedZones",          "MigrationRoutes",     "BreedingGrounds",     "WinterRanges",
    "WaterHoles",          "HedgerowLinks",       "StepStones",          "ForestPatches",
    "GrasslandPatches",    "WetlandPatches",      "UrbanEdges",          "RailLines",
    "LivestockPaths",      "HuntingZones",        "CameraTraps",         "TrackingCollars",
    "RoadkillSurveys",     "VegetationManagement","FundingPrograms",     "LandownerAgreements",
    "SeasonalClosures",    "PredatorRanges"
};

static const char* FAMILY_NAMES[NUM_FAMILIES] = {
    "ForestCorridorOps",  "RiverBankTransit",   "RoadCrossingControl", "FarmEdgeStewardship",
    "BridgeOverpassOps",  "CulvertPassageOps",  "FenceBarrierMgmt",    "TrafficLaneFlow",
    "SpeedZoneControl",   "MigrationRouting",   "BreedingSanctuary",   "WinterRangeCare",
    "WaterHoleNetwork",   "HedgerowLinkage",    "StepStoneRestore",    "ForestPatchMgmt",
    "GrasslandPatchMgmt", "WetlandPatchMgmt",   "UrbanEdgeBuffer",     "RailLineCrossing",
    "CameraTelemetry",    "FundingGovernance"
};

static const char* ROLE_ACTIONS[ROLES_PER_FAMILY] = {
    "migrate", "cross", "funnel", "monitor", "restore",
    "fragment", "calm", "close", "divert", "survey",
    "collar", "maintain", "fund", "agree", "protect"
};

static EcoKind classify_eco(std::size_t id) {
    switch (id) {
        case 10: case 11: case 12: case 15: case 16: case 17: case 29:
            return EcoKind::HabitatPatch;
        case 0: case 1: case 3: case 9: case 13: case 14: case 20: case 27:
            return EcoKind::MigrationCorridor;
        case 2: case 4: case 5: case 6:
            return EcoKind::CrossingStructure;
        case 7: case 8: case 18: case 19: case 28:
            return EcoKind::TrafficRoadway;
        default:
            return EcoKind::GovernanceMonitor;
    }
}

Registry Registry::build() {
    Registry reg;
    reg.roles.reserve(NUM_ROLES);
    for (std::size_t f = 0; f < NUM_FAMILIES; ++f) {
        for (std::size_t r = 0; r < ROLES_PER_FAMILY; ++r) {
            std::size_t id = f * ROLES_PER_FAMILY + r;
            char code_buf[16];
            std::snprintf(code_buf, sizeof(code_buf), "ROLE_%03zu", id);
            Role role;
            role.id = id;
            role.code = code_buf;
            role.family = FAMILY_NAMES[f];
            role.name = std::string(FAMILY_NAMES[f]) + "_" + ROLE_ACTIONS[r];
            role.jobdesk = std::string("Execute ") + ROLE_ACTIONS[r] + " protocol in " + FAMILY_NAMES[f];
            role.authorization = std::string("AUTH_") + FAMILY_NAMES[f] + "_L" + std::to_string((r % 3) + 1);
            role.action = ROLE_ACTIONS[r];
            reg.roles.push_back(std::move(role));
        }
    }

    reg.ecosystems.reserve(NUM_ECOSYSTEMS);
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        EcoKind k = classify_eco(e);
        std::size_t cluster = e % NUM_CORRIDOR_CLUSTERS;
        std::int64_t base_anim = 28 + static_cast<std::int64_t>((e * 5) % 21);
        std::int64_t base_hab = 45 + static_cast<std::int64_t>((e * 7) % 35);
        std::int64_t base_cross = 14 + static_cast<std::int64_t>((e * 3) % 15);
        double conn = 0.55 + static_cast<double>((e * 4) % 25) * 0.01;
        EcosystemSpec spec;
        spec.id = e;
        spec.name = ECOSYSTEM_NAMES[e];
        spec.kind = k;
        spec.cluster_id = cluster;
        spec.base_animals = base_anim;
        spec.base_habitat_area = base_hab;
        spec.base_crossing_cap = base_cross;
        spec.target_connectivity = conn;
        spec.objective = std::string("Maintain safe migration connectivity in ") + ECOSYSTEM_NAMES[e];
        spec.primary_metric = std::string(ECOSYSTEM_NAMES[e]) + "_safe_crossing_ratio";
        spec.process_rule = std::string("RULE_TRANSHUMANCE_") + std::to_string(e);
        spec.traffic_dist = "Poisson(lambda_traffic)";
        spec.group_dist = "Gamma(alpha_herd, beta_herd)";
        spec.crossing_dist = "Beta(alpha_cross, beta_cross)";
        spec.patch_dist = "Categorical(forest, grassland, wetland, edge)";
        spec.control_benchmark = 105.0 + static_cast<double>(e) * 7.6 + static_cast<double>(cluster) * 3.8;
        spec.fixture_target = static_cast<double>(base_anim) * conn;
        reg.ecosystems.push_back(std::move(spec));
    }

    reg.entities.reserve(NUM_ENTITIES);
    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        std::size_t eco_id = i / ENTITIES_PER_ECO;
        std::size_t local_idx = i % ENTITIES_PER_ECO;
        std::size_t role_id = i % NUM_ROLES;
        const auto& eco = reg.ecosystems[eco_id];
        char code_buf[16];
        std::snprintf(code_buf, sizeof(code_buf), "ENT_%04zu", i);
        Entity ent;
        ent.id = i;
        ent.code = code_buf;
        ent.role_id = role_id;
        ent.ecosystem_id = eco_id;
        ent.cluster_id = eco.cluster_id;
        ent.migration_drive = 0.50 + static_cast<double>(i % 9) * 0.05;
        ent.barrier_sensitivity = 0.40 + static_cast<double>((i * 7) % 11) * 0.04;
        ent.base_capacity = eco.base_crossing_cap + static_cast<std::int64_t>(local_idx % 7);
        ent.initial_animals = eco.base_animals / 2 + static_cast<std::int64_t>(local_idx % 8);
        ent.habitat_quality = 0.55 + static_cast<double>((i * 3) % 15) * 0.025;
        reg.entities.push_back(std::move(ent));
        reg.role_counts[role_id] += 1;
        reg.eco_counts[eco_id] += 1;
    }

    for (std::size_t a = 0; a < NUM_ECOSYSTEMS; ++a) {
        EcoKind ka = reg.ecosystems[a].kind;
        std::size_t ca = reg.ecosystems[a].cluster_id;
        for (std::size_t b = 0; b < NUM_ECOSYSTEMS; ++b) {
            if (a == b) {
                reg.eco_graph[a][b] = PairRelation::SharedCorridor;
                continue;
            }
            EcoKind kb = reg.ecosystems[b].kind;
            std::size_t cb = reg.ecosystems[b].cluster_id;
            PairRelation rel = PairRelation::NoProcessRoute;
            if (ka == EcoKind::HabitatPatch && kb == EcoKind::MigrationCorridor) {
                rel = PairRelation::HabitatLink;
            } else if (ka == EcoKind::MigrationCorridor && kb == EcoKind::CrossingStructure) {
                rel = PairRelation::StructureRoute;
            } else if (ka == EcoKind::CrossingStructure && kb == EcoKind::HabitatPatch) {
                rel = PairRelation::RoadCrossing;
            } else if (ka == EcoKind::TrafficRoadway &&
                       (kb == EcoKind::CrossingStructure || kb == EcoKind::MigrationCorridor)) {
                rel = PairRelation::TrafficBarrier;
            } else if (ca == cb) {
                rel = PairRelation::SharedCorridor;
            }
            reg.eco_graph[a][b] = rel;
        }
    }

    return reg;
}

} // namespace transhumance
