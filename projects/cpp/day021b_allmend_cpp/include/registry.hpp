#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace allmend {

constexpr int NUM_ENTITIES = 1020;
constexpr int NUM_ROLES = 330;
constexpr int NUM_FAMILIES = 22;
constexpr int ROLES_PER_FAMILY = 15;
constexpr int NUM_ECOSYSTEMS = 30;
constexpr int ENTITIES_PER_ECO = 34;
constexpr int NUM_CLUSTERS = 10;
constexpr int64_t DIRECTED_PAIRS = static_cast<int64_t>(NUM_ENTITIES) * (NUM_ENTITIES - 1);

enum class RouteKind : uint8_t {
    NoProcessRoute = 0,
    RotationLink = 1,
    WaterAccess = 2,
    BorderTrespass = 3,
    PatrolDispatch = 4,
    ForageConflict = 5
};

struct RoleFamily {
    int id;
    std::string code;
    std::string group;
    int base_auth;
};

struct Role {
    int id;
    std::string code;
    std::string name;
    int family_id;
    std::string jobdesk;
    std::string auth;
    std::string action;
};

struct Ecosystem {
    int id;
    std::string name;
    std::string sector;
    std::string dist_family;
    double base_forage_cap;
    double base_trample_rate;
    double base_patrol_power;
    double control_benchmark;
};

struct Entity {
    int id;
    std::string code;
    int role_id;
    int eco_id;
    int cluster_id;
    bool is_small_flock;
    double forage_cap;
    double trample_sens;
    double patrol_power;
};

struct Registry {
    std::vector<RoleFamily> families;
    std::vector<Role> roles;
    std::vector<Ecosystem> ecosystems;
    std::vector<Entity> entities;
    std::vector<int> role_usage;

    // Struct-of-Arrays (SoA) for hot-loop all-pairs evaluation
    std::vector<uint8_t> ent_eco;
    std::vector<uint8_t> ent_cluster;
    std::vector<uint8_t> ent_sector;
    std::vector<uint8_t> ent_small_flock;
    std::vector<double> ent_forage_cap;
    std::vector<double> ent_trample_sens;
    std::vector<uint8_t> route_matrix;
};

Registry build_registry();

} // namespace allmend
