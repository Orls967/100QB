#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace catasto {

constexpr int kNumEntities = 1020;
constexpr int kNumRoles = 330;
constexpr int kNumRoleFamilies = 22;
constexpr int kRolesPerFamily = 15;
constexpr int kNumEcosystems = 30;
constexpr int kEntitiesPerEco = 34;
constexpr int kNumClusters = 10;
constexpr uint64_t kExpectedDirectedPairs = 1039380ULL;

enum class TerrainKind : uint8_t {
    OpenRural = 0,
    OpenUrban = 1,
    CanopyForest = 2,
    TideCoastal = 3,
    Institutional = 4
};

struct RoleSpec {
    int role_id;
    int family_id;
    std::string code;
    std::string title;
    std::string jobdesk;
    std::string authority;
    std::string primary_action;
};

struct EcosystemSpec {
    int eco_id;
    std::string name;
    TerrainKind terrain;
    double base_arrival_rate;
    double base_parcel_area_mu;
    double base_error_alpha;
    double base_error_beta;
    double mediation_skill;
    double fee_multiplier;
    double marker_decay_scale;
    int capacity_weight;
    std::string primary_metric;
};

struct EntitySpec {
    int entity_id;
    std::string code;
    int role_id;
    int eco_id;
    int cluster_id;
    TerrainKind terrain;
    double area_propensity;
    double survey_precision;
    double dispute_propensity;
    double fee_base;
    int neighbor_a;
    int neighbor_b;
    int office_hub;
    int court_hub;
};

struct CadastralRegistry {
    std::vector<RoleSpec> roles;
    std::vector<EcosystemSpec> ecosystems;
    std::vector<EntitySpec> entities;
    std::vector<int> role_usage_counts;
    int unused_roles;
    int min_role_usage;
    bool one_role_per_entity;
    bool one_eco_per_entity;
};

CadastralRegistry build_cadastral_registry();
int classify_route_kind(const CadastralRegistry& reg, int i, int j);
const char* route_kind_label(int kind);

}  // namespace catasto
