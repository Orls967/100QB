#include "pairs.hpp"

#include <algorithm>
#include "rng.hpp"

namespace zunft {

WorkerScratch WorkerScratch::create(const Registry& reg) {
    WorkerScratch ws;
    ws.visited.assign(BITMAP_WORDS, 0ULL);
    ws.skill_affinity.resize(NUM_ENTITIES);
    ws.material_efficiency.resize(NUM_ENTITIES);
    ws.heritage_sensitivity.resize(NUM_ENTITIES);
    ws.eco_id.resize(NUM_ENTITIES);
    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        ws.skill_affinity[i] = reg.entities[i].skill_affinity;
        ws.material_efficiency[i] = reg.entities[i].material_efficiency;
        ws.heritage_sensitivity[i] = reg.entities[i].heritage_sensitivity;
        ws.eco_id[i] = reg.entities[i].ecosystem_id;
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
        const double sa_i = ws.skill_affinity[i];
        const double me_i = ws.material_efficiency[i];
        const double hs_i = ws.heritage_sensitivity[i];
        const std::size_t row_base = i * NUM_ENTITIES;

        for (std::size_t j = 0; j < NUM_ENTITIES; ++j) {
            if (i == j) {
                continue;
            }
            if (i == hole_i && j == hole_j) {
                continue;
            }
            const std::size_t ej = ws.eco_id[j];
            const PairRelation rel = reg.eco_graph[ei][ej];
            const double noise = pair_noise(i, j, scenario_id);
            const double rel_w =
                (rel == PairRelation::NoProcessRoute) ? 0.15
                : ((rel == PairRelation::RestorationDependency) ? 1.15 : 0.85);
            const double score =
                rel_w * (0.45 * sa_i * ws.skill_affinity[j] +
                         0.35 * me_i * ws.material_efficiency[j] +
                         0.20 * hs_i * ws.heritage_sensitivity[j]) +
                0.05 * noise;

            ps.score_sum += score;
            ps.route_counts[static_cast<std::size_t>(rel)] += 1;
            ps.observed_pairs += 1;

            const std::size_t bit_idx = row_base + j;
            ws.visited[bit_idx >> 6] |= (1ULL << (bit_idx & 63ULL));
        }
    }

    // Bitmap verification for missing_pairs and self_pairs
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

} // namespace zunft
