#include "pairs.hpp"

#include <algorithm>
#include "rng.hpp"

namespace gye {

WorkerScratch WorkerScratch::create(const Registry& reg) {
    WorkerScratch ws;
    ws.visited.assign(BITMAP_WORDS, 0ULL);
    ws.eco_id.resize(NUM_ENTITIES);
    ws.cluster_id.resize(NUM_ENTITIES);
    ws.risk_tier.resize(NUM_ENTITIES);
    ws.premium_sensitivity.resize(NUM_ENTITIES);
    ws.hazard_exposure.resize(NUM_ENTITIES);
    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        ws.eco_id[i] = reg.entities[i].ecosystem_id;
        ws.cluster_id[i] = reg.entities[i].cluster_id;
        ws.risk_tier[i] = reg.entities[i].risk_tier;
        ws.premium_sensitivity[i] = reg.entities[i].premium_sensitivity;
        ws.hazard_exposure[i] = reg.entities[i].hazard_exposure;
    }
    return ws;
}

PairSummary EvaluateAllPairs(
    const Registry& reg,
    WorkerScratch& ws,
    std::size_t scenario_id,
    std::size_t hole_i,
    std::size_t hole_j) {
    std::fill(ws.visited.begin(), ws.visited.end(), 0ULL);
    PairSummary ps;
    ps.expected_pairs = DIRECTED_PAIRS;

    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        const std::size_t ei = ws.eco_id[i];
        const std::size_t ci = ws.cluster_id[i];
        const double rt_i = ws.risk_tier[i];
        const double ps_i = ws.premium_sensitivity[i];
        const double he_i = ws.hazard_exposure[i];
        const std::size_t row_base = i * NUM_ENTITIES;

        for (std::size_t j = 0; j < NUM_ENTITIES; ++j) {
            if (i == j) {
                continue;
            }
            if (i == hole_i && j == hole_j) {
                continue;
            }
            const std::size_t ej = ws.eco_id[j];
            const PairRelation rel = reg.pool_graph[ei][ej];
            const double noise = pair_noise(i, j, scenario_id);
            const double cluster_boost = (ci == ws.cluster_id[j]) ? 1.18 : 0.94;
            const double rel_w =
                (rel == PairRelation::NoProcessRoute) ? 0.12
                : ((rel == PairRelation::SharedHazardZone) ? 1.22
                : ((rel == PairRelation::ClaimDependency) ? 1.10 : 0.90));
            const double score =
                rel_w * cluster_boost *
                (0.40 * rt_i * ws.risk_tier[j] +
                 0.35 * he_i * ws.hazard_exposure[j] * 100.0 +
                 0.25 * ps_i * ws.premium_sensitivity[j]) +
                0.05 * noise;

            ps.score_sum += score;
            ps.route_counts[static_cast<std::size_t>(rel)] += 1;
            ps.observed_pairs += 1;

            const std::size_t bit_idx = row_base + j;
            ws.visited[bit_idx >> 6] |= (1ULL << (bit_idx & 63ULL));
        }
    }

    std::size_t missing = 0;
    std::size_t self_cnt = 0;
    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        const std::size_t row_base = i * NUM_ENTITIES;
        for (std::size_t j = 0; j < NUM_ENTITIES; ++j) {
            const std::size_t bit_idx = row_base + j;
            const bool set = (ws.visited[bit_idx >> 6] & (1ULL << (bit_idx & 63ULL))) != 0ULL;
            if (i == j) {
                if (set) ++self_cnt;
            } else {
                if (!set) ++missing;
            }
        }
    }
    ps.missing_pairs = missing;
    ps.self_pairs = self_cnt;
    return ps;
}

} // namespace gye
