#pragma once

#include "distribution.hpp"
#include "ecosystems.hpp"
#include "pricing.hpp"
#include "registry.hpp"
#include "stock.hpp"
#include <array>
#include <cstdint>
#include <vector>

namespace annona::pairs {

inline constexpr std::size_t kBitmapWords = (registry::kNumEntities * registry::kNumEntities + 63) / 64;

struct WorkerScratch {
    std::vector<uint64_t> visited;
    std::vector<int> eco_id;
    std::vector<double> stock_init;
    std::vector<double> storage_cap;
    std::vector<double> price_sens;
    std::vector<double> spoilage_rate;
    std::vector<double> smallholder_w;
    std::array<uint8_t, registry::kNumEcosystems * registry::kNumEcosystems> eco_graph{};
    std::array<ecosystems::EcoProfile, registry::kNumEcosystems> profiles{};
    std::vector<stock::EcoStockState> stock_states;
    std::vector<distribution::EcoOrderState> order_states;
    std::vector<pricing::EcoPriceState> price_states;
    std::vector<int> unmet_buf;
};

struct PairAuditResult {
    int expected_pairs{registry::kDirectedPairs};
    int observed_pairs{0};
    int missing_pairs{0};
    int self_pairs{0};
    std::array<int, 6> route_counts{};
    double score_sum{0.0};
};

WorkerScratch make_worker_scratch(const registry::Registry& reg);
PairAuditResult evaluate_all_pairs(WorkerScratch& ws, int scenario_id, int hole_i = -1, int hole_j = -1) noexcept;

} // namespace annona::pairs
