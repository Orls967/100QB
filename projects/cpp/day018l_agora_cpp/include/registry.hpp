#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace agora {

inline constexpr std::size_t kNumEntities = 1020;
inline constexpr std::size_t kNumFamilies = 22;
inline constexpr std::size_t kRolesPerFamily = 15;
inline constexpr std::size_t kNumRoles = kNumFamilies * kRolesPerFamily; // 330
inline constexpr std::size_t kNumEcosystems = 30;
inline constexpr std::size_t kEntitiesPerEco = 34;
inline constexpr std::size_t kNumClusters = 10;
inline constexpr std::size_t kDirectedPairs = kNumEntities * (kNumEntities - 1); // 1039380
inline constexpr std::size_t kNumTimeSteps = 630;
inline constexpr std::size_t kNumStages = 165;

struct RoleSpec {
    std::size_t role_id;
    std::size_t family_id;
    std::string code;
    const char* action_tag;
    uint8_t clearance_tier;
};

struct EntitySoA {
    std::vector<std::size_t> entity_id;
    std::vector<std::size_t> role_id;
    std::vector<std::size_t> ecosystem_id;
    std::vector<std::size_t> cluster_id;
    std::vector<uint8_t> market_tier; // 0=vendor_stall, 1=lane_infra, 2=office_permit, 3=patrol_support
    std::vector<double> location_score;
    std::vector<double> compliance_propensity;
    std::vector<double> turnover_affinity;
};

struct MarketLaneEdge {
    std::size_t from_cluster;
    std::size_t to_cluster;
    double lane_length_m;
    double foot_density_mult;
    uint8_t canopy_covered;
};

struct EcosystemBenchmark {
    std::size_t eco_id;
    const char* name;
    double traffic_mult;
    double permit_cost_mult;
    double weather_exposure;
    double turnover_mult;
    double control_revenue_score;
    double control_compliance_score;
    const char* primary_objective;
};

class Registry {
public:
    std::vector<RoleSpec> roles;
    EntitySoA entities;
    std::vector<MarketLaneEdge> lane_edges;
    std::vector<EcosystemBenchmark> ecosystems;

    static Registry Build();
    static const char* EcosystemName(std::size_t eco_id);
    std::size_t CountDistinctEcosystems() const;
};

} // namespace agora
