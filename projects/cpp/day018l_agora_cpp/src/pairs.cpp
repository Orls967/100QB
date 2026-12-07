#include "pairs.hpp"
#include "rng.hpp"

namespace agora {

WorkerScratch::WorkerScratch() {
    const std::size_t total_bits = kNumEntities * kNumEntities;
    const std::size_t words = (total_bits + 63) / 64;
    pair_bitmap.assign(words, 0ULL);
}

void WorkerScratch::ClearBitmap() {
    std::fill(pair_bitmap.begin(), pair_bitmap.end(), 0ULL);
}

void WorkerScratch::MarkPair(std::size_t i, std::size_t j) {
    const std::size_t bit_idx = i * kNumEntities + j;
    pair_bitmap[bit_idx >> 6] |= (1ULL << (bit_idx & 63));
}

bool WorkerScratch::IsMarked(std::size_t i, std::size_t j) const {
    const std::size_t bit_idx = i * kNumEntities + j;
    return (pair_bitmap[bit_idx >> 6] & (1ULL << (bit_idx & 63))) != 0;
}

AllPairsResult EvaluateAllPairs(
    const Registry& reg,
    std::size_t scenario_id,
    WorkerScratch& scratch,
    bool has_hole,
    std::size_t hole_i,
    std::size_t hole_j
) {
    scratch.ClearBitmap();
    const std::size_t n = reg.entities.entity_id.size();
    std::size_t observed = 0;
    double flux_acc = 0.0;
    std::size_t shared_lane = 0;
    std::size_t permit_link = 0;
    std::size_t no_route = 0;

    for (std::size_t i = 0; i < n; ++i) {
        const std::size_t ci = reg.entities.cluster_id[i];
        const uint8_t ti = reg.entities.market_tier[i];
        const double lsi = reg.entities.location_score[i];
        const double cpi = reg.entities.compliance_propensity[i];

        for (std::size_t j = 0; j < n; ++j) {
            if (i == j) {
                continue;
            }
            if (has_hole && i == hole_i && j == hole_j) {
                continue;
            }
            observed += 1;
            scratch.MarkPair(i, j);

            const std::size_t cj = reg.entities.cluster_id[j];
            const uint8_t tj = reg.entities.market_tier[j];
            if (ci == cj) {
                shared_lane += 1;
            } else if (ti == 0 && tj == 2) {
                permit_link += 1;
            } else {
                no_route += 1;
            }

            const double noise = PairHashNoise(i, j, scenario_id);
            const double w = (lsi + reg.entities.location_score[j]) * 0.5
                + (cpi - reg.entities.turnover_affinity[j]) * 0.2
                + 0.05 * noise;
            flux_acc += w;
        }
    }

    std::size_t missing = 0;
    std::size_t self_p = 0;
    for (std::size_t i = 0; i < n; ++i) {
        if (scratch.IsMarked(i, i)) {
            self_p += 1;
        }
        for (std::size_t j = 0; j < n; ++j) {
            if (i != j && !scratch.IsMarked(i, j)) {
                missing += 1;
            }
        }
    }

    return AllPairsResult{
        observed,
        missing,
        self_p,
        flux_acc / static_cast<double>(std::max<std::size_t>(1, observed)),
        shared_lane,
        permit_link,
        no_route,
    };
}

} // namespace agora
