#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace gye {

constexpr std::size_t NUM_ENTITIES = 1020;
constexpr std::size_t NUM_ROLES = 330;
constexpr std::size_t NUM_FAMILIES = 22;
constexpr std::size_t NUM_ROLES_PER_FAMILY = 15;
constexpr std::size_t NUM_ECOSYSTEMS = 30;
constexpr std::size_t ENTITIES_PER_ECO = 34;
constexpr std::size_t NUM_CLUSTERS = 10;
constexpr std::size_t NUM_TICKS = 630;
constexpr std::size_t TICKS_PER_SEASON = 210;
constexpr std::size_t NUM_STAGES = 165;
constexpr std::size_t DIRECTED_PAIRS = NUM_ENTITIES * (NUM_ENTITIES - 1);

enum class PairRelation : std::uint8_t {
    NoProcessRoute = 0,
    SharedHazardZone = 1,
    RiskPoolLink = 2,
    ClaimDependency = 3,
    ReinsuranceLink = 4,
    SubsidyRoute = 5
};

const char* pair_relation_name(PairRelation rel) noexcept;

struct RoleDef {
    std::size_t id = 0;
    std::size_t family_id = 0;
    std::string code;
    std::string name;
    std::string jobdesk;
    std::string authorization;
    std::string action;
};

struct EntityDef {
    std::size_t id = 0;
    std::string code;
    std::size_t role_id = 0;
    std::size_t ecosystem_id = 0;
    std::size_t cluster_id = 0;
    double risk_tier = 1.0;
    double premium_sensitivity = 1.0;
    double hazard_exposure = 1.0;
    std::int64_t base_insured_value = 100;
};

struct Registry {
    std::array<RoleDef, NUM_ROLES> roles;
    std::array<EntityDef, NUM_ENTITIES> entities;
    std::array<std::array<PairRelation, NUM_ECOSYSTEMS>, NUM_ECOSYSTEMS> pool_graph{};

    static Registry build();
};

struct RegistryAudit {
    std::size_t entities = 0;
    std::size_t roles = 0;
    std::size_t ecosystems = 0;
    std::size_t unused_roles = 0;
    std::size_t min_role_usage = 0;
    std::size_t invalid_entities = 0;
    bool ok = false;
};

RegistryAudit check_registry(const Registry& reg);

} // namespace gye
