#include "pairs.hpp"
#include "rng.hpp"

#include <algorithm>

namespace annona::pairs {

WorkerScratch make_worker_scratch(const registry::Registry& reg) {
    WorkerScratch ws;
    ws.visited.assign(kBitmapWords, 0ULL);
    ws.eco_id.resize(registry::kNumEntities);
    ws.stock_init.resize(registry::kNumEntities);
    ws.storage_cap.resize(registry::kNumEntities);
    ws.price_sens.resize(registry::kNumEntities);
    ws.spoilage_rate.resize(registry::kNumEntities);
    ws.smallholder_w.resize(registry::kNumEntities);

    for (int i = 0; i < registry::kNumEntities; ++i) {
        const auto& e = reg.entities[i];
        ws.eco_id[i] = e.ecosystem_id;
        ws.stock_init[i] = e.stock_init;
        ws.storage_cap[i] = e.storage_cap;
        ws.price_sens[i] = e.price_sensitivity;
        ws.spoilage_rate[i] = e.spoilage_rate;
        ws.smallholder_w[i] = e.smallholder_weight;
    }
    for (int k = 0; k < registry::kNumEcosystems * registry::kNumEcosystems; ++k) {
        ws.eco_graph[k] = static_cast<uint8_t>(reg.eco_graph[k]);
    }
    ws.profiles = ecosystems::build_profiles(reg);
    ws.stock_states.resize(registry::kNumEcosystems);
    ws.order_states.resize(registry::kNumEcosystems);
    ws.price_states.resize(registry::kNumEcosystems);
    ws.unmet_buf.resize(registry::kNumEcosystems);
    return ws;
}

PairAuditResult evaluate_all_pairs(WorkerScratch& ws, int scenario_id, int hole_i, int hole_j) noexcept {
    std::fill(ws.visited.begin(), ws.visited.end(), 0ULL);

    PairAuditResult res;
    constexpr int n = registry::kNumEntities;
    const uint64_t sc_u = static_cast<uint64_t>(scenario_id);
    static constexpr double kEdgeWeights[6] = {0.04, 1.00, 0.90, 0.85, 0.78, 0.35};

    const int* eco_id = ws.eco_id.data();
    const double* stk = ws.stock_init.data();
    const double* cap = ws.storage_cap.data();
    const double* psens = ws.price_sens.data();
    const double* spoil = ws.spoilage_rate.data();
    const double* smallw = ws.smallholder_w.data();
    const uint8_t* graph = ws.eco_graph.data();
    uint64_t* visited = ws.visited.data();

    double score_sum = 0.0;
    int observed = 0;
    std::array<int, 6> rcounts{};

    for (int i = 0; i < n; ++i) {
        const int ei = eco_id[i];
        const double si = stk[i];
        const double pi = psens[i];
        const double sp_i = spoil[i];
        const double sm_i = smallw[i];
        const int row_base = i * n;
        const int g_row = ei * registry::kNumEcosystems;

        for (int j = 0; j < n; ++j) {
            if (i == j) {
                continue;
            }
            if (i == hole_i && j == hole_j) {
                continue;
            }
            const int idx = row_base + j;
            visited[idx >> 6] |= (1ULL << (idx & 63));
            ++observed;

            const int ej = eco_id[j];
            const uint8_t kind = graph[g_row + ej];
            rcounts[kind]++;

            const double noise = rng::pair_noise(static_cast<uint64_t>(i), static_cast<uint64_t>(j), sc_u);
            const double attr = (si * psens[j] + pi * stk[j]) * 0.02 +
                                (cap[j] / (cap[i] + 1.0)) * 0.12 +
                                (sm_i - smallw[j]) * 0.10 -
                                (sp_i + spoil[j]) * 0.05;
            score_sum += kEdgeWeights[kind] * attr + 0.02 * noise;
        }
    }

    int missing = 0;
    int self_pairs = 0;
    for (int i = 0; i < n; ++i) {
        const int row_base = i * n;
        const int diag_idx = row_base + i;
        if ((visited[diag_idx >> 6] & (1ULL << (diag_idx & 63))) != 0ULL) {
            ++self_pairs;
        }
        for (int j = 0; j < n; ++j) {
            if (i == j) {
                continue;
            }
            const int idx = row_base + j;
            if ((visited[idx >> 6] & (1ULL << (idx & 63))) == 0ULL) {
                ++missing;
            }
        }
    }

    res.observed_pairs = observed;
    res.missing_pairs = missing;
    res.self_pairs = self_pairs;
    res.route_counts = rcounts;
    res.score_sum = score_sum;
    return res;
}

} // namespace annona::pairs
