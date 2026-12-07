#pragma once

#include "chargers.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace komorebi {

inline constexpr size_t kNumRoleFamilies = 22;
inline constexpr size_t kRolesPerFamily = 15;
inline constexpr size_t kNumRoles = kNumRoleFamilies * kRolesPerFamily;  // 330
inline constexpr size_t kNumEntities = kNumEcosystems * kEntitiesPerEcosystem;  // 1020
inline constexpr size_t kNumClusters = 10;

struct RoleSpec {
    uint16_t id;
    std::string code;
    const char* family;
    std::string name;
    std::string jobdesk;
    uint8_t authority_level;
    const char* primary_action;
};

struct EntitySpec {
    uint16_t id;
    std::string code;
    uint16_t role_id;
    uint8_t ecosystem_id;
    uint8_t cluster_id;
    EcoDomain domain;
    double capacity_units;
    double feeder_limit_kw;
    double tariff_sensitivity;
    bool highway_flag;
};

enum class RouteKind : uint8_t {
    ChargerRoute = 0,
    LoadLink = 1,
    SitingLink = 2,
    SharedFeeder = 3,
    CapacityConflict = 4,
    NoProcessRoute = 5
};

const char* RouteKindStr(RouteKind rk);

struct ClusterStats {
    uint8_t cluster_id = 0;
    size_t entity_count = 0;
    size_t highway_count = 0;
    double total_capacity = 0.0;
    double total_feeder_kw = 0.0;
};

struct Registry {
    std::vector<RoleSpec> roles;
    std::vector<EntitySpec> entities;
    std::array<uint16_t, kNumRoles> role_counts{};
    std::array<uint16_t, kNumEcosystems> eco_counts{};

    static Registry Build();
    uint16_t MinRoleCoverage() const;
    RouteKind ClassifyRoute(size_t i, size_t j) const;
    std::array<ClusterStats, kNumClusters> ComputeClusterStats() const;
};

}  // namespace komorebi
