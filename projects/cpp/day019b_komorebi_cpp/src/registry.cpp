#include "registry.hpp"
#include <cstdio>

namespace komorebi {

static const char* kFamilies[kNumRoleFamilies] = {
    "CorridorIntake", "ChargerDispatch", "QueueManagement", "ReservationDesk",
    "FeederProtection", "SubstationControl", "SolarIntegration", "StorageBalancing",
    "TariffSignaling", "RouteGuidance", "FleetScheduling", "DepotOperations",
    "HomeSubsidy", "FastBaySiting", "PermitProcessing", "CrewMaintenance",
    "PaymentClearing", "GridCurtailment", "PeakShaving", "TrafficSensing",
    "GrantAllocation", "ClusterCoordination"
};

static const char* kTiers[kRolesPerFamily] = {
    "Operator", "Specialist", "Planner", "Analyst", "Dispatcher",
    "Controller", "Engineer", "Auditor", "Coordinator", "Monitor",
    "Steward", "Scheduler", "Broker", "Verifier", "Lead"
};

const char* RouteKindStr(RouteKind rk) {
    switch (rk) {
        case RouteKind::ChargerRoute: return "charger_route";
        case RouteKind::LoadLink: return "load_link";
        case RouteKind::SitingLink: return "siting_link";
        case RouteKind::SharedFeeder: return "shared_feeder";
        case RouteKind::CapacityConflict: return "capacity_conflict";
        default: return "no_process_route";
    }
}

Registry Registry::Build() {
    Registry reg;
    reg.roles.reserve(kNumRoles);
    reg.entities.reserve(kNumEntities);

    for (size_t f = 0; f < kNumRoleFamilies; ++f) {
        for (size_t t = 0; t < kRolesPerFamily; ++t) {
            const uint16_t id = static_cast<uint16_t>(f * kRolesPerFamily + t);
            char code_buf[16];
            std::snprintf(code_buf, sizeof(code_buf), "ROLE_%03u", static_cast<unsigned>(id));
            const uint8_t auth = static_cast<uint8_t>((t % 5) + 1);
            const char* action = (f % 4 == 0) ? "assign_charger"
                               : (f % 4 == 1) ? "schedule_load"
                               : (f % 4 == 2) ? "expand_siting"
                                              : "balance_tariff";
            RoleSpec rs;
            rs.id = id;
            rs.code = code_buf;
            rs.family = kFamilies[f];
            rs.name = std::string(kFamilies[f]) + kTiers[t];
            rs.jobdesk = std::string("S31-") + kFamilies[f] + ": fungsi " + kTiers[t] + " tingkat-" + std::to_string(auth) + " (" + action + ")";
            rs.authority_level = auth;
            rs.primary_action = action;
            reg.roles.push_back(std::move(rs));
        }
    }

    const auto& ecos = GetEcosystems();
    for (size_t e = 0; e < kNumEntities; ++e) {
        const size_t eco_idx = e / kEntitiesPerEcosystem;
        const size_t local_idx = e % kEntitiesPerEcosystem;
        const size_t role_idx = e % kNumRoles;  // menjamin setiap peran dipakai >= 3 entitas
        const uint8_t cluster_id = static_cast<uint8_t>((eco_idx + local_idx / 4) % kNumClusters);
        const auto& eco = ecos[eco_idx];

        char code_buf[16];
        std::snprintf(code_buf, sizeof(code_buf), "ENT_%04zu", e);

        EntitySpec es;
        es.id = static_cast<uint16_t>(e);
        es.code = code_buf;
        es.role_id = static_cast<uint16_t>(role_idx);
        es.ecosystem_id = static_cast<uint8_t>(eco_idx);
        es.cluster_id = cluster_id;
        es.domain = eco.domain;
        es.capacity_units = (eco.base_capacity / static_cast<double>(kEntitiesPerEcosystem)) * (0.85 + 0.01 * static_cast<double>(local_idx));
        es.feeder_limit_kw = 150.0 + 12.0 * static_cast<double>(cluster_id) + 3.0 * static_cast<double>(local_idx % 8);
        es.tariff_sensitivity = 0.25 + 0.02 * static_cast<double>((e + eco_idx) % 25);
        es.highway_flag = (eco_idx == 0 || eco_idx == 4 || eco_idx == 12 || eco_idx == 13);

        reg.role_counts[role_idx] += 1;
        reg.eco_counts[eco_idx] += 1;
        reg.entities.push_back(std::move(es));
    }

    return reg;
}

uint16_t Registry::MinRoleCoverage() const {
    uint16_t mn = 65535;
    for (uint16_t c : role_counts) {
        if (c < mn) {
            mn = c;
        }
    }
    return mn;
}

RouteKind Registry::ClassifyRoute(size_t i, size_t j) const {
    const auto& a = entities[i];
    const auto& b = entities[j];
    const int da = static_cast<int>(a.domain);
    const int db = static_cast<int>(b.domain);

    if ((da == 0 && db == 1) || (da == 1 && db == 0) || (da == 4 && db == 0) || (da == 5 && db == 0)) {
        return RouteKind::ChargerRoute;
    }
    if ((da == 1 && db == 2) || (da == 2 && db == 3) || (da == 3 && db == 2)) {
        return RouteKind::LoadLink;
    }
    if ((da == 6 && db == 1) || (da == 6 && db == 0) || (da == 0 && db == 6)) {
        return RouteKind::SitingLink;
    }
    if ((da == 1 && db == 1) || (da == 2 && db == 2)) {
        return (a.cluster_id == b.cluster_id) ? RouteKind::CapacityConflict : RouteKind::SharedFeeder;
    }
    if (a.cluster_id == b.cluster_id) {
        return RouteKind::SharedFeeder;
    }
    return RouteKind::NoProcessRoute;
}

std::array<ClusterStats, kNumClusters> Registry::ComputeClusterStats() const {
    std::array<ClusterStats, kNumClusters> stats{};
    for (size_t c = 0; c < kNumClusters; ++c) {
        stats[c].cluster_id = static_cast<uint8_t>(c);
    }
    for (const auto& e : entities) {
        auto& st = stats[e.cluster_id % kNumClusters];
        ++st.entity_count;
        if (e.highway_flag) {
            ++st.highway_count;
        }
        st.total_capacity += e.capacity_units;
        st.total_feeder_kw += e.feeder_limit_kw;
    }
    return stats;
}

}  // namespace komorebi
