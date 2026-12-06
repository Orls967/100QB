#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace taxis {

constexpr int kNumEntities = 1020;
constexpr int kNumRoles = 330;
constexpr int kNumFamilies = 22;
constexpr int kRolesPerFamily = 15;
constexpr int kNumEcosystems = 30;
constexpr int kEntitiesPerEco = 34;
constexpr int kNumClusters = 10;
constexpr int64_t kDirectedPairs = static_cast<int64_t>(kNumEntities) * (kNumEntities - 1); // 1,039,380

struct Role {
    int id = 0;
    std::string code;
    int family_id = 0;
    std::string family_name;
    std::string name;
    std::string jobdesk;
    int auth_level = 1;
    std::string action;
};

struct EcosystemSpec {
    int id = 0;
    std::string name;
    uint8_t layer = 0; // 0=service, 1=track/hub, 2=rolling/depot, 3=crew/ctrl, 4=support/passenger
    std::string objective;
    std::string key_metric;
    std::string rule_code;
    int64_t base_capacity = 0;
    double ctrl_benchmark = 0.0;
    double fixture_value = 0.0;
};

struct EntitySoA {
    std::array<int, kNumEntities> id{};
    std::array<int, kNumEntities> role_id{};
    std::array<int, kNumEntities> eco_id{};
    std::array<int, kNumEntities> cluster_id{};
    std::array<uint8_t, kNumEntities> service_tier{};
    std::array<double, kNumEntities> slot_cap{};
    std::array<double, kNumEntities> reliability{};
    std::array<double, kNumEntities> buffer_margin{};
};

struct OpEdge {
    int from_eco = 0;
    int to_eco = 0;
    uint8_t route_code = 0;
    std::string route_name;
    int64_t cap_unit = 0;
};

struct Registry {
    std::array<Role, kNumRoles> roles{};
    std::array<EcosystemSpec, kNumEcosystems> ecosystems{};
    EntitySoA entities{};
    std::array<int, kNumRoles> role_counts{};
    std::vector<OpEdge> op_graph;
    std::array<std::array<uint8_t, kNumEcosystems>, kNumEcosystems> eco_route{};
};

Registry build_registry();

} // namespace taxis
