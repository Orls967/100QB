#pragma once

#include <array>
#include <cstdint>
#include <string>

namespace annona::registry {

inline constexpr int kNumEntities = 1020;
inline constexpr int kNumRoles = 330;
inline constexpr int kNumFamilies = 22;
inline constexpr int kRolesPerFamily = 15;
inline constexpr int kNumEcosystems = 30;
inline constexpr int kEntitiesPerEco = 34;
inline constexpr int kNumClusters = 10;
inline constexpr int kNumTimeSteps = 630;
inline constexpr int kSeasonLength = 210;
inline constexpr int kNumStages = 165;
inline constexpr int kDirectedPairs = kNumEntities * (kNumEntities - 1); // 1,039,380

enum class GraphEdgeKind : uint8_t {
    NoProcessRoute = 0,
    SharedStore,
    SupplyRoute,
    PriceLink,
    StorageLink,
    CapacityConflict
};

struct Role {
    int id;
    std::string code;
    int family_id;
    std::string family_name;
    std::string name;
    std::string jobdesk;
    std::string authorization;
    std::string action;
};

struct EcosystemMeta {
    int id;
    std::string name;
    int cluster_id;
    uint8_t category; // 0=StoreDepot, 1=Processor, 2=SupplyMarket, 3=MemberLogistics, 4=InspectionCredit
    int base_storage;
    int base_buffer_stock;
    double price_index;
};

struct Entity {
    int id;
    std::string code;
    int role_id;
    int ecosystem_id;
    int cluster_id;
    double stock_init;
    double storage_cap;
    double price_sensitivity;
    double spoilage_rate;
    double smallholder_weight;
};

struct Registry {
    std::array<Role, kNumRoles> roles;
    std::array<EcosystemMeta, kNumEcosystems> ecosystems;
    std::array<Entity, kNumEntities> entities;
    std::array<int, kNumRoles> role_counts{};
    std::array<int, kNumEcosystems> eco_counts{};
    std::array<GraphEdgeKind, kNumEcosystems * kNumEcosystems> eco_graph{};
};

const char* edge_kind_name(GraphEdgeKind k) noexcept;
Registry build_registry();

} // namespace annona::registry
