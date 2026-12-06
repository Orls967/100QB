#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

#include "movement.hpp"
#include "registry.hpp"

namespace transhumance {

struct EcoDomainDef {
    std::size_t id;
    const char* name;
    const char* objective;
    const char* primary_metric;
    const char* process_rule;
    const char* traffic_dist;
    const char* group_dist;
    const char* crossing_dist;
    const char* patch_dist;
    double bridge_affinity;
    double barrier_penalty;
    double habitat_resilience;
    double traffic_exposure;
    double fixture_min_score;
};

struct EcoBenchmarkResult {
    std::size_t eco_id;
    std::string name;
    double control_score;
    double safe_cross_est;
    double barrier_risk;
    bool fixture_valid;
};

struct DisruptionCatalogEntry {
    std::size_t id;
    const char* code;
    std::size_t start_tick;
    std::size_t duration_ticks;
    std::size_t affected_clusters;
    double migration_mult;
    double traffic_mult;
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

struct CorridorClusterEntry {
    std::size_t id;
    const char* code;
    const char* primary_habitat;
    const char* crossing_node;
    double connectivity_weight;
    double traffic_weight;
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
const std::array<RegimeCatalogEntry, NUM_MIGR_REGIMES>& migration_catalog();
const std::array<RegimeCatalogEntry, NUM_TRAFFIC_REGIMES>& traffic_catalog();
const std::array<RegimeCatalogEntry, NUM_RULES>& rule_catalog();
const std::array<RegimeCatalogEntry, NUM_CAP_LEVELS>& capacity_catalog();
const std::array<CorridorClusterEntry, NUM_CORRIDOR_CLUSTERS>& cluster_catalog();

std::vector<EcoBenchmarkResult> evaluate_ecosystem_benchmarks(const Registry& reg);
std::size_t count_distinct_benchmarks(const std::vector<EcoBenchmarkResult>& benches);
bool verify_all_ecosystem_fixtures(const Registry& reg);
bool verify_all_catalogs();
std::vector<EcoMatrixCell> build_eco_interaction_matrix(const Registry& reg);
std::array<double, NUM_ECOSYSTEMS> compute_corridor_readiness(
    const Registry& reg,
    CapacityLevel cap,
    DisruptionProfile disruption);

} // namespace transhumance
