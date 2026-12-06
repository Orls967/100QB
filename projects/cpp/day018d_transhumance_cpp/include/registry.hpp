#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace transhumance {

constexpr std::size_t NUM_ENTITIES = 1020;
constexpr std::size_t NUM_ROLES = 330;
constexpr std::size_t NUM_FAMILIES = 22;
constexpr std::size_t ROLES_PER_FAMILY = 15;
constexpr std::size_t NUM_ECOSYSTEMS = 30;
constexpr std::size_t ENTITIES_PER_ECO = 34;
constexpr std::size_t DIRECTED_PAIRS = NUM_ENTITIES * (NUM_ENTITIES - 1); // 1,039,380
constexpr std::size_t NUM_TIME_STEPS = 630;
constexpr std::size_t NUM_STAGES = 165;
constexpr std::size_t NUM_CORRIDOR_CLUSTERS = 10;

enum class PairRelation : std::uint8_t {
    NoProcessRoute = 0,
    SharedCorridor = 1,
    RoadCrossing = 2,
    StructureRoute = 3,
    HabitatLink = 4,
    TrafficBarrier = 5,
};

const char* pair_relation_str(PairRelation r);

enum class EcoKind : std::uint8_t {
    HabitatPatch = 0,
    MigrationCorridor = 1,
    CrossingStructure = 2,
    TrafficRoadway = 3,
    GovernanceMonitor = 4,
};

struct Role {
    std::size_t id;
    std::string code;
    std::string family;
    std::string name;
    std::string jobdesk;
    std::string authorization;
    std::string action;
};

struct EcosystemSpec {
    std::size_t id;
    std::string name;
    EcoKind kind;
    std::size_t cluster_id;
    std::int64_t base_animals;
    std::int64_t base_habitat_area;
    std::int64_t base_crossing_cap;
    double target_connectivity;
    std::string objective;
    std::string primary_metric;
    std::string process_rule;
    std::string traffic_dist;
    std::string group_dist;
    std::string crossing_dist;
    std::string patch_dist;
    double control_benchmark;
    double fixture_target;
};

struct Entity {
    std::size_t id;
    std::string code;
    std::size_t role_id;
    std::size_t ecosystem_id;
    std::size_t cluster_id;
    double migration_drive;
    double barrier_sensitivity;
    std::int64_t base_capacity;
    std::int64_t initial_animals;
    double habitat_quality;
};

struct Registry {
    std::vector<Role> roles;
    std::vector<EcosystemSpec> ecosystems;
    std::vector<Entity> entities;
    std::array<std::array<PairRelation, NUM_ECOSYSTEMS>, NUM_ECOSYSTEMS> eco_graph{};
    std::array<std::size_t, NUM_ROLES> role_counts{};
    std::array<std::size_t, NUM_ECOSYSTEMS> eco_counts{};

    static Registry build();
};

} // namespace transhumance
