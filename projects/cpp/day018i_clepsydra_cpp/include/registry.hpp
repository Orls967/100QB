#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace clepsydra {

inline constexpr std::size_t NUM_ENTITIES = 1020;
inline constexpr std::size_t NUM_FAMILIES = 22;
inline constexpr std::size_t ROLES_PER_FAMILY = 15;
inline constexpr std::size_t NUM_ROLES = NUM_FAMILIES * ROLES_PER_FAMILY;
inline constexpr std::size_t NUM_ECOSYSTEMS = 30;
inline constexpr std::size_t ENTITIES_PER_ECO = 34;
inline constexpr std::size_t DIRECTED_PAIRS = NUM_ENTITIES * (NUM_ENTITIES - 1);
inline constexpr std::size_t NUM_TIME_STEPS = 630;
inline constexpr std::size_t NUM_STAGES = 165;
inline constexpr std::size_t NUM_CLUSTERS = 10;

struct RoleSpec {
    std::size_t id;
    std::size_t family_id;
    std::string code;
    std::string name;
    std::string mandate;
    std::uint8_t auth_level;
    std::string action_kind;
};

struct EntitySoA {
    std::vector<std::uint16_t> role_id;
    std::vector<std::uint8_t> eco_id;
    std::vector<std::uint8_t> cluster_id;
    std::vector<std::uint8_t> downstream_eco;
    std::vector<double> membrane_eff;
    std::vector<double> energy_intensity;
    std::vector<double> demand_weight;
    std::vector<double> brine_tolerance;
    std::vector<double> tariff_tier;
};

struct WaterEnergyEdge {
    std::size_t from_eco;
    std::size_t to_eco;
    double share;
    std::uint8_t kind; // 0=water, 1=reuse, 2=energy, 3=brine
};

struct Registry {
    std::vector<RoleSpec> roles;
    EntitySoA soa;
    std::vector<WaterEnergyEdge> edges;
    std::array<std::size_t, NUM_ECOSYSTEMS> eco_clusters{};
    std::array<std::size_t, NUM_ECOSYSTEMS> eco_downstream{};

    static Registry build();
};

const char* ecosystem_name(std::size_t eco_id);
std::size_t eco_cluster(std::size_t eco_id);

} // namespace clepsydra
