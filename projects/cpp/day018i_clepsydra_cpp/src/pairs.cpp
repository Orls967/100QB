#include "pairs.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cmath>

namespace clepsydra {

WorkerScratch::WorkerScratch() : bitmap(BITMAP_WORDS, 0ULL) {
    fed_state.reset(100, 50, 20);
}

void WorkerScratch::clear_bitmap() {
    std::fill(bitmap.begin(), bitmap.end(), 0ULL);
}

void WorkerScratch::set_pair(std::size_t i, std::size_t j) {
    const std::size_t idx = i * NUM_ENTITIES + j;
    bitmap[idx >> 6] |= (1ULL << (idx & 63U));
}

bool WorkerScratch::has_pair(std::size_t i, std::size_t j) const {
    const std::size_t idx = i * NUM_ENTITIES + j;
    return (bitmap[idx >> 6] & (1ULL << (idx & 63U))) != 0ULL;
}

static inline PairRouteReason classify_route(
    std::size_t eco_a, std::size_t eco_b,
    std::size_t cl_a, std::size_t cl_b,
    std::size_t ds_a) {
    if (eco_a == eco_b) return PairRouteReason::SharedMain;
    if (ds_a == eco_b) return PairRouteReason::ReuseLoop;
    if ((eco_a >= 7 && eco_a <= 10) && (eco_b == 5 || eco_b == 6 || eco_b == 13)) return PairRouteReason::EnergyLink;
    if (eco_a == 5 && (eco_b == 11 || eco_b == 12)) return PairRouteReason::BrineLink;
    if (cl_a == cl_b || eco_a == 23 || eco_b == 23) return PairRouteReason::TariffDependency;
    return PairRouteReason::NoProcessRoute;
}

AllPairsResult EvaluateAllPairs(
    const EntitySoA& soa,
    const Registry&,
    std::size_t scenario_id,
    WorkerScratch& scratch,
    bool has_hole,
    std::size_t hole_i,
    std::size_t hole_j) {

    scratch.clear_bitmap();
    AllPairsResult res{};

    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        const std::size_t eco_a = soa.eco_id[i];
        const std::size_t cl_a = soa.cluster_id[i];
        const std::size_t ds_a = soa.downstream_eco[i];
        const double me_a = soa.membrane_eff[i];
        const double ei_a = soa.energy_intensity[i];
        const double dw_a = soa.demand_weight[i];

        for (std::size_t j = 0; j < NUM_ENTITIES; ++j) {
            if (i == j) continue;
            if (has_hole && i == hole_i && j == hole_j) continue;

            const std::size_t eco_b = soa.eco_id[j];
            const std::size_t cl_b = soa.cluster_id[j];
            const PairRouteReason reason = classify_route(eco_a, eco_b, cl_a, cl_b, ds_a);

            double rw = 0.15;
            switch (reason) {
                case PairRouteReason::SharedMain: rw = 1.25; break;
                case PairRouteReason::ReuseLoop: rw = 1.35; break;
                case PairRouteReason::EnergyLink: rw = 1.15; break;
                case PairRouteReason::BrineLink: rw = 1.05; break;
                case PairRouteReason::TariffDependency: rw = 0.90; break;
                case PairRouteReason::NoProcessRoute: rw = 0.15; break;
            }
            const double base = me_a * 0.40 + soa.tariff_tier[j] * 0.30 + std::abs(ei_a - soa.energy_intensity[j]) * 0.25 + dw_a * 0.10 + soa.brine_tolerance[j] * 0.15;
            const double noise = pair_hash_noise(i, j, scenario_id) * 0.08;
            res.total_flux_index += base * rw + noise;
            res.route_counts[static_cast<std::size_t>(reason)] += 1;
            scratch.set_pair(i, j);
            res.observed_pairs += 1;
        }
    }

    for (std::size_t i = 0; i < NUM_ENTITIES; ++i) {
        if (scratch.has_pair(i, i)) res.self_pairs += 1;
        for (std::size_t j = 0; j < NUM_ENTITIES; ++j) {
            if (i != j && !scratch.has_pair(i, j)) res.missing_pairs += 1;
        }
    }
    return res;
}

} // namespace clepsydra
