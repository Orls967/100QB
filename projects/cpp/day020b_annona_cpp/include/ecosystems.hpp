#pragma once

#include "registry.hpp"
#include <array>
#include <string>

namespace annona::ecosystems {

struct EcoProfile {
    int id;
    std::string name;
    int cluster_id;
    std::string goal;
    std::string primary_metric;
    double benchmark_target;
    double order_arrival_rate;
    double harvest_yield_rate;
    double lapse_alpha;
    double lapse_beta;
    double spoilage_weibull_k;
    double spoilage_scale;
    double base_price;
};

struct EcoBenchmark {
    int eco_id;
    std::string name;
    double control_score;
    double storage_index;
    double expected_fulfillment;
};

std::array<EcoProfile, registry::kNumEcosystems> build_profiles(const registry::Registry& reg);
std::array<EcoBenchmark, registry::kNumEcosystems> evaluate_benchmarks(const registry::Registry& reg);
int verify_distinctness(const std::array<EcoBenchmark, registry::kNumEcosystems>& benches);
int verify_fixtures(const registry::Registry& reg);
double compute_cluster_storage_efficiency(const registry::Registry& reg, int cluster_id);
double compute_seasonal_price_elasticity(const EcoProfile& prof, int season_tick);
int verify_granary_network_routes(const registry::Registry& reg);
int verify_rule_priorities_distinct();

} // namespace annona::ecosystems
