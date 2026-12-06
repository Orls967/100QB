#include "pairs.hpp"
#include "rng.hpp"

namespace taxis {

PairAuditResult evaluate_all_pairs(
    PairWorkspace& ws,
    const Registry& reg,
    uint32_t sc_id,
    const PolicyConfig& pol,
    uint8_t disruption,
    int inject_hole_idx
) {
    ws.reset_bitmap();
    PairAuditResult res;
    res.expected_pairs = kDirectedPairs;

    const double pol_mult = pol.is_placebo ? 1.0 : (1.0 + 0.015 * static_cast<double>(pol.policy_id));
    const double dis_mult = 1.0 - 0.012 * static_cast<double>(disruption);

    for (int i = 0; i < kNumEntities; ++i) {
        const int eco_i = reg.entities.eco_id[i];
        const int cl_i = reg.entities.cluster_id[i];
        const double rel_i = reg.entities.reliability[i];
        const double cap_i = reg.entities.slot_cap[i];
        const double delay_i = ws.cluster_delay[cl_i];
        const int base_idx = i * kNumEntities;

        for (int j = 0; j < kNumEntities; ++j) {
            if (i == j) continue;
            const int flat_idx = base_idx + j;
            if (flat_idx == inject_hole_idx) continue;

            ws.bitmap[static_cast<size_t>(flat_idx >> 6)] |= (1ULL << static_cast<unsigned>(flat_idx & 63));
            ++res.observed_pairs;

            const int eco_j = reg.entities.eco_id[j];
            const uint8_t route = reg.eco_route[eco_i][eco_j];
            const uint64_t h = pair_hash(sc_id, static_cast<uint16_t>(i), static_cast<uint16_t>(j));
            const double noise = static_cast<double>(h & 0xFFFFULL) * (1.0 / 65536.0);

            switch (static_cast<PairReason>(route)) {
                case PairReason::SharedSlot: ++res.slot_count; break;
                case PairReason::TrainsetRotation: ++res.rotation_count; break;
                case PairReason::CrewDependency: ++res.crew_count; break;
                case PairReason::PassengerConnection: ++res.conn_count; break;
                case PairReason::DelayContagion: ++res.contagion_count; break;
                default: ++res.no_route_count; break;
            }

            if (route != 0) {
                const double rel_j = reg.entities.reliability[j];
                const double cap_j = reg.entities.slot_cap[j];
                const double fit = (rel_i * rel_j) * ((cap_i + cap_j) * 0.01);
                const double d_pen = 1.0 - 0.003 * delay_i;
                res.score_sum += fit * d_pen * pol_mult * dis_mult + noise * 0.02;
            } else {
                res.score_sum += (rel_i - reg.entities.reliability[j]) * 0.001 + noise * 0.0005;
            }
        }
    }

    for (int i = 0; i < kNumEntities; ++i) {
        const int base_idx = i * kNumEntities;
        for (int j = 0; j < kNumEntities; ++j) {
            const int flat_idx = base_idx + j;
            const bool bit_set = (ws.bitmap[static_cast<size_t>(flat_idx >> 6)] & (1ULL << static_cast<unsigned>(flat_idx & 63))) != 0;
            if (i == j) {
                if (bit_set) ++res.self_pairs;
            } else if (!bit_set) {
                ++res.missing_pairs;
            }
        }
    }

    return res;
}

} // namespace taxis
