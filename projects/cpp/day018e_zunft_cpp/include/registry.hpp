#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace zunft {

constexpr std::size_t NUM_ENTITIES = 1020;
constexpr std::size_t NUM_ROLES = 330;
constexpr std::size_t NUM_FAMILIES = 22;
constexpr std::size_t ROLES_PER_FAMILY = 15;
constexpr std::size_t NUM_ECOSYSTEMS = 30;
constexpr std::size_t ENTITIES_PER_ECO = 34;
constexpr std::size_t DIRECTED_PAIRS = NUM_ENTITIES * (NUM_ENTITIES - 1); // 1,039,380
constexpr std::size_t NUM_TIME_STEPS = 630;
constexpr std::size_t NUM_STAGES = 165;
constexpr std::size_t NUM_GUILD_CLUSTERS = 10;

enum class PairRelation : std::uint8_t {
    NoProcessRoute = 0,
    SharedSupplier = 1,
    SkillLineage = 2,
    RestorationDependency = 3,
    GuildLink = 4,
    PermitConflict = 5,
};

struct Role {
    std::size_t id;
    std::string code;
    std::string family;
    std::string name;
    std::string jobdesk;
    std::string authorization;
    std::string primary_action;
};

struct Ecosystem {
    std::size_t id;
    std::string name;
    std::size_t cluster_id;
    std::string category;
    std::vector<std::size_t> neighbors;
};

struct Entity {
    std::size_t id;
    std::string code;
    std::size_t role_id;
    std::size_t ecosystem_id;
    std::size_t cluster_id;
    double skill_affinity;
    double material_efficiency;
    double heritage_sensitivity;
};

struct Registry {
    std::vector<Role> roles;
    std::vector<Ecosystem> ecosystems;
    std::vector<Entity> entities;
    std::array<std::array<PairRelation, NUM_ECOSYSTEMS>, NUM_ECOSYSTEMS> eco_graph{};

    static Registry build();
};

const char* pair_relation_name(PairRelation rel);

} // namespace zunft
