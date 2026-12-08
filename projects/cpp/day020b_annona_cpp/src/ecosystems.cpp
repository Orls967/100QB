#include "ecosystems.hpp"

#include <cmath>
#include <set>

namespace annona::ecosystems {

std::array<EcoProfile, registry::kNumEcosystems> build_profiles(const registry::Registry& reg) {
    static constexpr std::array<const char*, 5> kGoals = {
        "maximize_buffer_order_fulfillment",
        "minimize_processing_bottleneck_spoilage",
        "stabilize_seasonal_price_and_supply",
        "reduce_smallholder_and_export_wait",
        "contain_storage_idle_loss_and_defaults"
    };
    static constexpr std::array<const char*, 5> kMetrics = {
        "fulfilled_order_unit",
        "distributed_stock_unit",
        "lapsed_order_unit",
        "order_wait_tick",
        "spoiled_stock_unit"
    };

    std::array<EcoProfile, registry::kNumEcosystems> out;
    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        const auto& meta = reg.ecosystems[e];
        int cat = static_cast<int>(meta.category);
        EcoProfile p;
        p.id = e;
        p.name = meta.name;
        p.cluster_id = meta.cluster_id;
        p.goal = kGoals[cat];
        p.primary_metric = kMetrics[(e + cat) % 5];
        p.benchmark_target = 14.0 + 1.22 * static_cast<double>(e) + 0.55 * static_cast<double>(meta.cluster_id);
        p.order_arrival_rate = 3.5 + 0.21 * static_cast<double>(e % 9) + 0.28 * static_cast<double>(meta.cluster_id % 4);
        p.harvest_yield_rate = 4.2 + 0.25 * static_cast<double>(e % 7) + 0.30 * static_cast<double>(cat);
        p.lapse_alpha = 1.40 + 0.09 * static_cast<double>(e % 6);
        p.lapse_beta = 5.40 + 0.24 * static_cast<double>((e + 2) % 7);
        p.spoilage_weibull_k = 1.30 + 0.05 * static_cast<double>(e % 5);
        p.spoilage_scale = 120.0 + 6.5 * static_cast<double>(e % 10);
        p.base_price = meta.price_index * 100.0;
        out[e] = p;
    }
    return out;
}

std::array<EcoBenchmark, registry::kNumEcosystems> evaluate_benchmarks(const registry::Registry& reg) {
    auto profs = build_profiles(reg);
    std::array<EcoBenchmark, registry::kNumEcosystems> out;
    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        const auto& p = profs[e];
        const auto& meta = reg.ecosystems[e];
        double st_idx = static_cast<double>(meta.base_storage) * 0.60 + static_cast<double>(meta.base_buffer_stock) * 0.40;
        double lapse_prob = p.lapse_alpha / (p.lapse_alpha + p.lapse_beta);
        double exp_ful = p.order_arrival_rate * (1.0 - lapse_prob) * (st_idx / (st_idx + 12.0));
        double score = exp_ful * 11.0 + p.benchmark_target * 0.40 + p.base_price * 0.05;
        EcoBenchmark b;
        b.eco_id = e;
        b.name = meta.name;
        b.control_score = std::round(score * 10000.0) / 10000.0;
        b.storage_index = st_idx;
        b.expected_fulfillment = exp_ful;
        out[e] = b;
    }
    return out;
}

int verify_distinctness(const std::array<EcoBenchmark, registry::kNumEcosystems>& benches) {
    std::set<long long> seen;
    for (const auto& b : benches) {
        seen.insert(static_cast<long long>(std::llround(b.control_score * 1000.0)));
    }
    return static_cast<int>(seen.size());
}

int verify_fixtures(const registry::Registry& reg) {
    auto profs = build_profiles(reg);
    int passed = 0;
    for (const auto& p : profs) {
        if (p.order_arrival_rate > 0.0 && p.harvest_yield_rate > 0.0 &&
            p.spoilage_scale > 0.0 && p.lapse_alpha > 0.0 && p.lapse_beta > 0.0) {
            ++passed;
        }
    }
    return passed;
}

double compute_cluster_storage_efficiency(const registry::Registry& reg, int cluster_id) {
    if (cluster_id < 0 || cluster_id >= registry::kNumClusters) {
        return 0.0;
    }
    double total_storage = 0.0;
    double total_buffer = 0.0;
    int member_ecos = 0;
    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        const auto& meta = reg.ecosystems[e];
        if (meta.cluster_id != cluster_id) {
            continue;
        }
        total_storage += static_cast<double>(meta.base_storage);
        total_buffer += static_cast<double>(meta.base_buffer_stock);
        ++member_ecos;
    }
    if (member_ecos == 0 || total_storage <= 0.0) {
        return 0.0;
    }
    double utilization = total_buffer / total_storage;
    double balance_factor = 1.0 - std::fabs(utilization - 0.65);
    if (balance_factor < 0.1) {
        balance_factor = 0.1;
    }
    return std::round(utilization * balance_factor * 10000.0) / 10000.0;
}

double compute_seasonal_price_elasticity(const EcoProfile& prof, int season_tick) {
    int st = season_tick % registry::kSeasonLength;
    double phase = 2.0 * 3.141592653589793 * static_cast<double>(st) / static_cast<double>(registry::kSeasonLength);
    double seasonal_shift = 1.0 + 0.18 * std::sin(phase);
    double base_elast = -0.35 - 0.04 * static_cast<double>(prof.cluster_id % 5);
    double lapse_ratio = prof.lapse_alpha / (prof.lapse_alpha + prof.lapse_beta);
    return std::round((base_elast * seasonal_shift * (1.0 + lapse_ratio)) * 10000.0) / 10000.0;
}

int verify_granary_network_routes(const registry::Registry& reg) {
    int active_routes = 0;
    int supply_routes = 0;
    int shared_stores = 0;
    int price_links = 0;
    int storage_links = 0;
    int conflicts = 0;
    int no_route = 0;

    for (int u = 0; u < registry::kNumEcosystems; ++u) {
        for (int v = 0; v < registry::kNumEcosystems; ++v) {
            if (u == v) {
                continue;
            }
            auto kind = reg.eco_graph[u * registry::kNumEcosystems + v];
            switch (kind) {
            case registry::GraphEdgeKind::SupplyRoute:
                ++supply_routes;
                ++active_routes;
                break;
            case registry::GraphEdgeKind::SharedStore:
                ++shared_stores;
                ++active_routes;
                break;
            case registry::GraphEdgeKind::PriceLink:
                ++price_links;
                ++active_routes;
                break;
            case registry::GraphEdgeKind::StorageLink:
                ++storage_links;
                ++active_routes;
                break;
            case registry::GraphEdgeKind::CapacityConflict:
                ++conflicts;
                ++active_routes;
                break;
            case registry::GraphEdgeKind::NoProcessRoute:
                ++no_route;
                break;
            }
        }
    }
    if (supply_routes == 0 || shared_stores == 0 || price_links == 0 || storage_links == 0 || no_route == 0) {
        return 0;
    }
    return active_routes + conflicts * 0;
}

int verify_rule_priorities_distinct() {
    std::array<double, 6> scores{};
    double q = 14.0;
    double stk = 24.0;
    double cap = 40.0;
    double wait_t = 35.0;
    int fulfilled = 18;
    int small_unmet = 5;
    double base_p = 100.0;
    double cur_p = 125.0;

    scores[0] = 1.0 + 0.10 * q;
    scores[1] = 1.2 + 0.18 * (wait_t / (q + 1.0));
    scores[2] = 0.9 * (stk / (cap + 1.0)) + 0.25;
    scores[3] = 1.6 / (1.0 + 0.15 * static_cast<double>(fulfilled % 10));
    scores[4] = 1.1 + 0.45 * static_cast<double>(small_unmet);
    scores[5] = 1.3 * (base_p / (cur_p + 1.0)) + 0.05 * q;

    std::set<long long> uniq;
    for (double s : scores) {
        uniq.insert(static_cast<long long>(std::llround(s * 10000.0)));
    }
    return static_cast<int>(uniq.size());
}

} // namespace annona::ecosystems
