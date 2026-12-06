#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "movement.hpp"
#include "registry.hpp"
#include "scenarios.hpp"

namespace transhumance {

enum class WildlifeGuild : int {
    Ungulate = 0,
    LargeCarnivore = 1,
    MesoMammal = 2,
    Amphibian = 3,
    GroundAvian = 4,
};
constexpr std::size_t NUM_GUILDS = 5;

enum class StructureKind : int {
    NoneAtGrade = 0,
    VegetatedOverpass = 1,
    BoxCulvert = 2,
    AmphibianTunnel = 3,
    CanopyBridge = 4,
    ExclusionFenceGate = 5,
};
constexpr std::size_t NUM_STRUCTURE_KINDS = 6;

struct GuildEcoProfile {
    std::size_t eco_id;
    WildlifeGuild guild;
    const char* guild_name;
    std::size_t peak_start_tick;
    std::size_t peak_end_tick;
    double road_avoidance;
    double mortality_sensitivity;
    double bridge_affinity;
    double culvert_affinity;
    double min_patch_connectivity;
};

struct StructureEngineeringSpec {
    StructureKind kind;
    const char* code;
    const char* label;
    double width_m;
    double height_m;
    double throughput_cap;
    double construction_cost_k;
    double annual_maint_k;
    double collision_reduction;
};

struct ClusterBottleneckMetric {
    std::size_t cluster_id;
    const char* cluster_code;
    double mean_traffic_load;
    double mean_habitat_frag;
    double bottleneck_score;
    double recommended_bridge_share;
    double recommended_culvert_share;
};

struct SeasonalRiskCell {
    std::size_t season_idx;
    std::size_t eco_id;
    DisruptionProfile disruption;
    double migration_flux;
    double collision_hazard;
    double barrier_delay_index;
    double composite_risk;
};

struct PolicyMitigationFit {
    PolicyId pol;
    WildlifeGuild guild;
    DisruptionProfile disruption;
    double safety_gain;
    double connectivity_gain;
    double traffic_penalty;
    double net_benefit_score;
};

const std::array<StructureEngineeringSpec, NUM_STRUCTURE_KINDS>& structure_specs();
const std::array<GuildEcoProfile, NUM_ECOSYSTEMS * NUM_GUILDS>& guild_eco_catalog();

std::vector<ClusterBottleneckMetric> compute_cluster_bottlenecks(
    const Registry& reg,
    const std::vector<ScenarioResult>& results);

std::vector<SeasonalRiskCell> compute_seasonal_risk_matrix(
    const Registry& reg,
    DisruptionProfile disruption);

std::vector<PolicyMitigationFit> evaluate_policy_mitigation_matrix(
    const Registry& reg);

bool verify_telemetry_invariants(const Registry& reg);

void write_telemetry_summary_json(
    const std::string& path,
    const Registry& reg,
    const std::vector<ScenarioResult>& results);

} // namespace transhumance
