#include "pairs.hpp"
#include "rng.hpp"
#include <cstring>

namespace stoa {

void PairNetwork::init_from_registry(const Registry& reg) {
    const auto& ents = reg.entities();
    for (int32_t i = 0; i < NUM_ENTITIES; ++i) {
        const auto& e = ents[static_cast<size_t>(i)];
        size_t ui = static_cast<size_t>(i);
        eco_id[ui] = e.eco_id;
        role_id[ui] = e.role_id;
        tier_affinity[ui] = e.tier_affinity;
        cap_q10[ui] = static_cast<int32_t>(e.capacity_weight * 10.0 + 0.5);
        wear_q10[ui] = static_cast<int32_t>(e.wear_sensitivity * 10.0 + 0.5);
        rel_q10[ui] = static_cast<int32_t>(e.catalog_reliability * 100.0 + 0.5);
    }

    for (int32_t a = 0; a < NUM_ECOSYSTEMS; ++a) {
        for (int32_t b = 0; b < NUM_ECOSYSTEMS; ++b) {
            int32_t diff = (a > b) ? (a - b) : (b - a);
            uint8_t adj = (diff <= 4 || ((a + b) % 7 == 0)) ? 1 : 0;
            int32_t dist = (a == b) ? 1 : (2 + diff);
            size_t idx = static_cast<size_t>(a * NUM_ECOSYSTEMS + b);
            eco_adj[idx] = adj;
            eco_dist[idx] = dist;
        }
    }
}

AllPairsResult eval_all_pairs(
    const PairNetwork& net,
    PairScratch& scratch,
    const ScenarioParams& params,
    double effective_cap_mult,
    int32_t hole_i,
    int32_t hole_j,
    int32_t sens_toggle_edge) {

    scratch.bitmap.fill(0ULL);
    AllPairsResult out;
    out.expected_pairs = DIRECTED_PAIRS;

    const int32_t cap_scale_q10 = static_cast<int32_t>(effective_cap_mult * 10.0 + 0.5);
    const int32_t cut_eco = (params.disturbance == 6 || params.disturbance == 7 || params.disturbance == 9)
                              ? (params.disturbance % NUM_ECOSYSTEMS)
                              : -1;
    const uint32_t scen_mix = static_cast<uint32_t>(params.scenario_id * 2654435761U);
    uint64_t h = FNV1A_OFFSET;

    for (int32_t i = 0; i < NUM_ENTITIES; ++i) {
        const size_t ui = static_cast<size_t>(i);
        const int32_t ei = net.eco_id[ui];
        const int32_t ri = net.role_id[ui];
        const int32_t ti = net.tier_affinity[ui];
        const int32_t ci = (net.cap_q10[ui] * cap_scale_q10) / 10;
        const int32_t wi = net.wear_q10[ui];
        const uint64_t row_base = static_cast<uint64_t>(i) * static_cast<uint64_t>(NUM_ENTITIES);
        const int32_t eco_row = ei * NUM_ECOSYSTEMS;

        for (int32_t j = 0; j < NUM_ENTITIES; ++j) {
            if (i == j) {
                // SIM-11: diagonal skipped without evaluation; self_pairs remains 0
                continue;
            }
            if (!(i == hole_i && j == hole_j)) {
                const uint64_t bit_idx = row_base + static_cast<uint64_t>(j);
                scratch.bitmap[bit_idx >> 6] |= (1ULL << (bit_idx & 63U));
            }
            out.observed_pairs++;

            const size_t uj = static_cast<size_t>(j);
            const int32_t ej = net.eco_id[uj];
            const int32_t rj = net.role_id[uj];
            const int32_t tj = net.tier_affinity[uj];
            const int32_t cj = net.cap_q10[uj];
            const int32_t rel_j = net.rel_q10[uj];

            uint8_t adj = net.eco_adj[static_cast<size_t>(eco_row + ej)];
            if (sens_toggle_edge && ei == 0 && ej == 1) {
                adj = 0;
            }
            if (params.policy == 4 && !adj && ((ei + ej) % 3 == 0)) {
                adj = 1;
            }

            // Deterministic pair noise depending on (i, j, scenario_id) and both entities' attributes
            uint32_t mix = static_cast<uint32_t>((i * 73856093) ^ (j * 19349663) ^ scen_mix ^ ((ri + rj) * 83492791));
            mix ^= (mix >> 16);
            const int32_t pair_noise = static_cast<int32_t>(mix & 7U);

            uint32_t outcome = 0;
            if (ei == ej) {
                out.local_links++;
                outcome = 1;
            } else if (adj && ei != cut_eco && ej != cut_eco && (ci + cj + rel_j - wi * 2 - pair_noise) > 95) {
                if (ti == tj || ((mix & 3U) != 0U)) {
                    out.interlibrary_links++;
                    outcome = 2;
                } else {
                    out.blocked_links++;
                    outcome = 3;
                }
            } else {
                out.blocked_links++;
                outcome = 3;
            }
            h ^= static_cast<uint64_t>(outcome + static_cast<uint32_t>((i ^ j) & 15));
            h *= FNV1A_PRIME;
        }
    }

    // Audit bitmap for missing pairs
    int64_t missing = 0;
    for (int32_t i = 0; i < NUM_ENTITIES; ++i) {
        const uint64_t row_base = static_cast<uint64_t>(i) * static_cast<uint64_t>(NUM_ENTITIES);
        for (int32_t j = 0; j < NUM_ENTITIES; ++j) {
            if (i == j) continue;
            const uint64_t bit_idx = row_base + static_cast<uint64_t>(j);
            if ((scratch.bitmap[bit_idx >> 6] & (1ULL << (bit_idx & 63U))) == 0ULL) {
                ++missing;
            }
        }
    }
    out.missing_pairs = missing;
    out.pair_hash = h;
    return out;
}

} // namespace stoa
