#include "pairs.hpp"

#include <algorithm>

namespace transhumance {

WorkerScratch WorkerScratch::create(const Registry& reg) {
    WorkerScratch ws;
    ws.visited.assign(BITMAP_WORDS, 0ULL);
    ws.migr_drive.reserve(NUM_ENTITIES);
    ws.barrier_sens.reserve(NUM_ENTITIES);
    ws.hab_quality.reserve(NUM_ENTITIES);
    ws.eco_id.reserve(NUM_ENTITIES);
    for (const auto& ent : reg.entities) {
        ws.migr_drive.push_back(ent.migration_drive);
        ws.barrier_sens.push_back(ent.barrier_sensitivity);
        ws.hab_quality.push_back(ent.habitat_quality);
        ws.eco_id.push_back(ent.ecosystem_id);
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

    PairSummary res;
    res.expected_pairs = DIRECTED_PAIRS;
    std::uint64_t sc_salt = (static_cast<std::uint64_t>(scenario_id) + 1ULL) * 0x94d049bb133111ebULL;

    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        double ei_mig = ws.migr_drive[i];
        double ei_bar = ws.barrier_sens[i];
        double ei_hq = ws.hab_quality[i];
        std::size_t ei_eco = ws.eco_id[i];
        const auto& eco_row = reg.eco_graph[ei_eco];
        std::uint64_t i_salt = (static_cast<std::uint64_t>(i) + 1ULL) * 0x9e3779b97f4a7c15ULL;
        std::size_t row_base = i * NUM_ENTITIES;

        for (std::size_t j = 0; j < NUM_ENTITIES; ++j) {
            if (i == j) continue;
            if (i == hole_i && j == hole_j) continue;

            std::size_t idx = row_base + j;
            ws.visited[idx >> 6] |= (1ULL << (idx & 63));
            res.observed_pairs += 1;

            PairRelation rel = eco_row[ws.eco_id[j]];
            res.route_counts[static_cast<std::size_t>(rel)] += 1;

            std::uint64_t z = i_salt
                            ^ ((static_cast<std::uint64_t>(j) + 1ULL) * 0xbf58476d1ce4e5b9ULL)
                            ^ sc_salt;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            z ^= (z >> 31);
            double noise = static_cast<double>(static_cast<std::int64_t>(z >> 11) - 4503599627370496LL)
                         * (1.0 / 4503599627370496.0);

            double hab_diff = (ei_hq - ws.hab_quality[j]) * 0.14;
            double barrier = (ei_bar + ws.barrier_sens[j]) * 0.22;
            double rel_w = 0.16 + static_cast<double>(static_cast<std::uint8_t>(rel)) * 0.11;
            double score = (ei_mig * ws.migr_drive[j]) * (rel_w + hab_diff - barrier) + noise * 0.05;
            res.score_sum += score;
        }
    }

    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        std::size_t diag = i * NUM_ENTITIES + i;
        if ((ws.visited[diag >> 6] & (1ULL << (diag & 63))) != 0ULL) {
            res.self_pairs += 1;
        }
        std::size_t row_base = i * NUM_ENTITIES;
        for (std::size_t j = 0; j < NUM_ENTITIES; ++j) {
            if (i == j) continue;
            std::size_t idx = row_base + j;
            if ((ws.visited[idx >> 6] & (1ULL << (idx & 63))) == 0ULL) {
                res.missing_pairs += 1;
            }
        }
    }

    return res;
}

} // namespace transhumance
