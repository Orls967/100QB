#include "registry.hpp"
#include "rng.hpp"

#include <cstdio>

namespace taxis {

namespace {
const std::array<const char*, kNumEcosystems> kEcoNames = {{
    "CommuterLines",
    "FreightLines",
    "DepotYards",
    "StationHubs",
    "TrackSegments",
    "JunctionSwitches",
    "PlatformTracks",
    "SignalBlocks",
    "TrainsetPools",
    "SpareTrainsets",
    "MaintenanceBays",
    "CrewRosters",
    "RelievingCrews",
    "TimetableDesks",
    "DispatchCenters",
    "PassengerFlows",
    "FreightTerminals",
    "TurnbackSidings",
    "PowerSections",
    "WeatherSensors",
    "LevelCrossings",
    "InterchangeCorridors",
    "DelayLedgers",
    "ReplacementBuses",
    "CleaningYards",
    "InspectionPits",
    "ShuntingYards",
    "TicketGates",
    "PlatformStaff",
    "IncidentTeams",
}};

const std::array<uint8_t, kNumEcosystems> kEcoLayers = {{
    0, 0, 2, 1, 1, 1, 1, 1, 2, 2,
    2, 3, 3, 3, 3, 4, 0, 1, 1, 4,
    1, 1, 3, 4, 2, 2, 2, 4, 4, 3,
}};

const std::array<const char*, kNumFamilies> kFamilyNames = {{
    "SlotAlloc", "SwitchCtrl", "PlatformOps", "SignalBlock",
    "TrainRotation", "SpareHold", "MaintBay", "CrewRoster",
    "ReliefDispatch", "TimetableSync", "HubInterchange", "FreightPath",
    "TurnbackOps", "PowerFeed", "WeatherWatch", "CrossingGuard",
    "DelayLedger", "BusBridge", "CleanYard", "InspectPit",
    "ShuntMove", "IncidentResp",
}};

const std::array<const char*, kRolesPerFamily> kRoleVerbs = {{
    "Allocator", "Dispatcher", "Controller", "Monitor", "Scheduler",
    "Coordinator", "Guard", "Balancer", "Verifier", "Router",
    "Planner", "Inspector", "Supervisor", "Estimator", "Steward",
}};
} // namespace

Registry build_registry() {
    Registry reg;
    SplitMix64 sm(0x5441584953533138ULL); // "TAXISS18"

    for (int f = 0; f < kNumFamilies; ++f) {
        for (int r = 0; r < kRolesPerFamily; ++r) {
            const int id = f * kRolesPerFamily + r;
            char code_buf[16];
            std::snprintf(code_buf, sizeof(code_buf), "RL%03d", id);
            char act_buf[48];
            std::snprintf(act_buf, sizeof(act_buf), "act_%s_%02d", kRoleVerbs[r], f);

            reg.roles[id].id = id;
            reg.roles[id].code = code_buf;
            reg.roles[id].family_id = f;
            reg.roles[id].family_name = kFamilyNames[f];
            reg.roles[id].name = std::string(kFamilyNames[f]) + "_" + kRoleVerbs[r];
            reg.roles[id].jobdesk = "Operate synthetic " + reg.roles[id].name + " in S18 rail federation";
            reg.roles[id].auth_level = 1 + (id % 5);
            reg.roles[id].action = act_buf;
        }
    }

    for (int e = 0; e < kNumEcosystems; ++e) {
        const uint8_t layer = kEcoLayers[e];
        const int64_t base_cap = 380 + (e % 7) * 55 + static_cast<int64_t>(layer) * 30;
        char metric_buf[32];
        std::snprintf(metric_buf, sizeof(metric_buf), "eco_%02d_punctuality_unit", e);
        char rule_buf[32];
        std::snprintf(rule_buf, sizeof(rule_buf), "RAIL_RULE_%02d", e);

        reg.ecosystems[e].id = e;
        reg.ecosystems[e].name = kEcoNames[e];
        reg.ecosystems[e].layer = layer;
        reg.ecosystems[e].objective = std::string("Maintain synthetic ") + kEcoNames[e] + " timetable & rotation integrity";
        reg.ecosystems[e].key_metric = metric_buf;
        reg.ecosystems[e].rule_code = rule_buf;
        reg.ecosystems[e].base_capacity = base_cap;
        reg.ecosystems[e].ctrl_benchmark = static_cast<double>(base_cap) * 0.78 + static_cast<double>(e) * 1.45;
        reg.ecosystems[e].fixture_value = static_cast<double>(base_cap) * 0.72 + static_cast<double>(layer) * 11.25;
    }

    for (int i = 0; i < kNumEntities; ++i) {
        const int eco_id = i / kEntitiesPerEco;
        const int role_id = i % kNumRoles;
        const int cluster_id = i % kNumClusters;
        reg.role_counts[role_id]++;
        const double u1 = static_cast<double>(sm.next() % 1000ULL) / 1000.0;
        const double u2 = static_cast<double>(sm.next() % 1000ULL) / 1000.0;

        reg.entities.id[i] = i;
        reg.entities.role_id[i] = role_id;
        reg.entities.eco_id[i] = eco_id;
        reg.entities.cluster_id[i] = cluster_id;
        reg.entities.service_tier[i] = static_cast<uint8_t>(i % 3);
        reg.entities.slot_cap[i] = 36.0 + u1 * 34.0 + static_cast<double>(eco_id % 5) * 2.5;
        reg.entities.reliability[i] = 0.80 + u2 * 0.17;
        reg.entities.buffer_margin[i] = 4.0 + static_cast<double>((i * 5) % 12);
    }

    auto add_edge = [&](int from, int to, uint8_t code, const char* name, int64_t cap_u) {
        reg.eco_route[from][to] = code;
        reg.op_graph.push_back(OpEdge{from, to, code, name, cap_u});
    };

    // 1. shared_slot (code 1): CommuterLines(0)/FreightLines(1)/FreightTerminals(16) -> TrackSegments(4)/JunctionSwitches(5)/SignalBlocks(7)/LevelCrossings(20)/PowerSections(18) -> StationHubs(3)/PlatformTracks(6)/TurnbackSidings(17)
    for (int src : {0, 1, 16}) {
        for (int mid : {4, 5, 7, 18, 20}) {
            add_edge(src, mid, 1, "shared_slot", 1100);
        }
    }
    for (int mid : {4, 5, 7, 18, 20}) {
        for (int dst : {3, 6, 17}) {
            add_edge(mid, dst, 1, "shared_slot", 980);
        }
    }

    // 2. trainset_rotation (code 2): TrainsetPools(8)/SpareTrainsets(9) <-> DepotYards(2)/MaintenanceBays(10)/CleaningYards(24)/InspectionPits(25)/ShuntingYards(26) <-> CommuterLines(0)/FreightLines(1)
    for (int pool : {8, 9}) {
        for (int dep : {2, 10, 24, 25, 26}) {
            add_edge(pool, dep, 2, "trainset_rotation", 720);
            add_edge(dep, pool, 2, "trainset_rotation", 720);
        }
        for (int line : {0, 1}) {
            add_edge(pool, line, 2, "trainset_rotation", 840);
            add_edge(line, pool, 2, "trainset_rotation", 840);
        }
    }

    // 3. crew_dependency (code 3): CrewRosters(11)/RelievingCrews(12) -> CommuterLines(0)/FreightLines(1)/StationHubs(3)/DepotYards(2)
    for (int cr : {11, 12}) {
        for (int dst : {0, 1, 2, 3}) {
            add_edge(cr, dst, 3, "crew_dependency", 650);
            add_edge(dst, cr, 3, "crew_dependency", 650);
        }
    }

    // 4. passenger_connection (code 4): StationHubs(3)/InterchangeCorridors(21)/PassengerFlows(15) <-> CommuterLines(0)/ReplacementBuses(23)/TicketGates(27)/PlatformStaff(28)
    for (int hub : {3, 21, 15}) {
        for (int dst : {0, 23, 27, 28}) {
            add_edge(hub, dst, 4, "passenger_connection", 880);
            add_edge(dst, hub, 4, "passenger_connection", 880);
        }
    }

    // 5. delay_contagion (code 5): TimetableDesks(13)/DispatchCenters(14)/DelayLedgers(22)/WeatherSensors(19)/IncidentTeams(29) <-> CommuterLines(0)/FreightLines(1)/StationHubs(3)/SignalBlocks(7)
    for (int ctrl : {13, 14, 22, 19, 29}) {
        for (int tgt : {0, 1, 3, 7}) {
            add_edge(ctrl, tgt, 5, "delay_contagion", 760);
            add_edge(tgt, ctrl, 5, "delay_contagion", 760);
        }
    }

    return reg;
}

} // namespace taxis
