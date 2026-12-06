#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "materials.hpp"
#include "registry.hpp"

namespace zunft {

struct EcoDomainDef {
    std::size_t id;
    const char* name;
    const char* objective;
    const char* primary_metric;
    const char* process_rule;
    const char* arrival_dist;
    const char* lead_dist;
    const char* duration_dist;
    const char* skill_dist;
    double skill_weight;
    double scarcity_risk;
    double heritage_value;
    double baseline_capacity;
    double fixture_min_score;
};

struct EcoBenchmarkResult {
    std::size_t eco_id;
    std::string name;
    double control_score;
    double work_est;
    double scarcity_exposure;
    bool fixture_valid;
};

struct DisruptionCatalogEntry {
    std::size_t id;
    const char* code;
    std::size_t start_tick;
    std::size_t duration_ticks;
    std::size_t affected_clusters;
    double supply_mult;
    double decay_mult;
    const char* description;
};

struct PolicyCatalogEntry {
    std::size_t id;
    const char* code;
    const char* name;
    const char* mechanism;
    const char* tradeoff;
};

struct RegimeCatalogEntry {
    std::size_t id;
    const char* code;
    const char* name;
    const char* distribution;
    const char* description;
};

struct GuildClusterEntry {
    std::size_t id;
    const char* code;
    const char* primary_craft;
    const char* hub_node;
    double skill_weight;
    double scarcity_weight;
};

struct EcoMatrixCell {
    std::size_t from_eco;
    std::size_t to_eco;
    PairRelation relation;
    double weight;
};

const std::array<EcoDomainDef, NUM_ECOSYSTEMS>& domain_catalog();
const std::array<DisruptionCatalogEntry, NUM_DISRUPTIONS>& disruption_catalog();
const std::array<PolicyCatalogEntry, NUM_POLICIES>& policy_catalog();
const std::array<RegimeCatalogEntry, NUM_SCARC_REGIMES>& scarcity_catalog();
const std::array<RegimeCatalogEntry, NUM_SKILL_REGIMES>& skill_catalog();
const std::array<RegimeCatalogEntry, NUM_RULES>& rule_catalog();
const std::array<RegimeCatalogEntry, NUM_CAP_LEVELS>& capacity_catalog();
const std::array<GuildClusterEntry, NUM_GUILD_CLUSTERS>& cluster_catalog();

std::vector<EcoBenchmarkResult> evaluate_ecosystem_benchmarks(const Registry& reg);
std::size_t count_distinct_benchmarks(const std::vector<EcoBenchmarkResult>& benches);
bool verify_all_ecosystem_fixtures(const Registry& reg);
bool verify_all_catalogs();
std::vector<EcoMatrixCell> build_eco_interaction_matrix(const Registry& reg);
std::array<double, NUM_ECOSYSTEMS> compute_workshop_readiness(
    const Registry& reg,
    CapacityLevel cap,
    DisruptionProfile disruption);

} // namespace zunft
