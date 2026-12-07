#include "pairs.hpp"
#include "rng.hpp"

#include <algorithm>

namespace komorebi {

PairScratch PairScratch::FromRegistry(const Registry& reg) {
    PairScratch ps;
    ps.bitmap.assign(kBitmapWords, 0ULL);
    ps.cluster.reserve(kNumEntities);
    ps.domain_code.reserve(kNumEntities);
    ps.cap.reserve(kNumEntities);
    ps.feeder_kw.reserve(kNumEntities);
    ps.tariff_sens.reserve(kNumEntities);

    for (const auto& e : reg.entities) {
        ps.cluster.push_back(e.cluster_id);
        ps.domain_code.push_back(static_cast<uint8_t>(e.domain));
        ps.cap.push_back(e.capacity_units);
        ps.feeder_kw.push_back(e.feeder_limit_kw);
        ps.tariff_sens.push_back(e.tariff_sensitivity);
    }

    for (size_t da = 0; da < 7; ++da) {
        for (size_t db = 0; db < 7; ++db) {
            uint8_t rk = static_cast<uint8_t>(RouteKind::NoProcessRoute);
            if ((da == 0 && db == 1) || (da == 1 && db == 0) || (da == 4 && db == 0) || (da == 5 && db == 0)) {
                rk = static_cast<uint8_t>(RouteKind::ChargerRoute);
            } else if ((da == 1 && db == 2) || (da == 2 && db == 3) || (da == 3 && db == 2)) {
                rk = static_cast<uint8_t>(RouteKind::LoadLink);
            } else if ((da == 6 && db == 1) || (da == 6 && db == 0) || (da == 0 && db == 6)) {
                rk = static_cast<uint8_t>(RouteKind::SitingLink);
            } else if ((da == 1 && db == 1) || (da == 2 && db == 2)) {
                rk = static_cast<uint8_t>(RouteKind::CapacityConflict);
            }
            ps.route_lut[da * 7 + db] = rk;
        }
    }
    return ps;
}

PairAuditResult EvaluateAllPairs(
    PairScratch& scratch,
    uint32_t scenario_id,
    double policy_scale,
    bool inject_hole) {
    std::fill(scratch.bitmap.begin(), scratch.bitmap.end(), 0ULL);

    uint64_t observed = 0;
    uint64_t energy_accum = 0;
    uint64_t pair_hash = 0xcbf29ce484222325ULL ^ static_cast<uint64_t>(scenario_id);
    std::array<uint64_t, 6> route_counts{};

    const size_t n = kNumEntities;
    const uint64_t sc_u64 = static_cast<uint64_t>(scenario_id);
    const uint64_t pol_q = std::max<uint64_t>(1ULL, static_cast<uint64_t>(policy_scale * 1024.0));

    for (size_t i = 0; i < n; ++i) {
        const uint8_t ci = scratch.cluster[i];
        const size_t di = scratch.domain_code[i];
        const uint64_t cap_i = static_cast<uint64_t>(scratch.cap[i] * 256.0);
        const uint64_t f_i = static_cast<uint64_t>(scratch.feeder_kw[i]);
        const uint64_t t_i = static_cast<uint64_t>(scratch.tariff_sens[i] * 256.0);
        const size_t row_base = i * n;
        const size_t lut_base = di * 7;

        for (size_t j = 0; j < n; ++j) {
            if (i == j) {
                continue;
            }
            if (inject_hole && i == 0 && j == 1) {
                continue;
            }

            const size_t bit_idx = row_base + j;
            scratch.bitmap[bit_idx >> 6] |= (1ULL << (bit_idx & 63U));
            ++observed;

            const uint8_t cj = scratch.cluster[j];
            const size_t dj = scratch.domain_code[j];
            uint8_t rk = scratch.route_lut[lut_base + dj];
            if (rk == 5 && ci == cj) {
                rk = 3;
            } else if (rk == 4 && ci != cj) {
                rk = 3;
            }
            route_counts[rk] += 1;

            const uint64_t cap_j = static_cast<uint64_t>(scratch.cap[j] * 256.0);
            const uint64_t f_j = static_cast<uint64_t>(scratch.feeder_kw[j]);
            const uint64_t t_j = static_cast<uint64_t>(scratch.tariff_sens[j] * 256.0);
            const uint64_t f_diff = (f_i > f_j) ? (f_i - f_j) : (f_j - f_i);

            const uint64_t noise = HashPairNoise(static_cast<uint32_t>(i), static_cast<uint32_t>(j), scenario_id) & 0xffULL;
            const uint64_t inter = (((cap_i + cap_j) ^ (t_i + t_j)) + f_diff * 7ULL + noise) * pol_q >> 10;

            energy_accum += (inter & 0xffffULL);
            if ((j & 63U) == 0) {
                pair_hash ^= (inter + sc_u64);
                pair_hash *= 0x0100000001b3ULL;
            }
        }
    }

    uint64_t self_pairs = 0;
    uint64_t total_bits = 0;
    for (uint64_t w : scratch.bitmap) {
        total_bits += static_cast<uint64_t>(__builtin_popcountll(w));
    }
    for (size_t i = 0; i < n; ++i) {
        const size_t diag = i * n + i;
        if (((scratch.bitmap[diag >> 6] >> (diag & 63U)) & 1ULL) != 0ULL) {
            ++self_pairs;
        }
    }
    const uint64_t non_diag = (total_bits >= self_pairs) ? (total_bits - self_pairs) : 0ULL;
    const uint64_t missing_pairs = (kExpectedPairs >= non_diag) ? (kExpectedPairs - non_diag) : 0ULL;

    PairAuditResult res;
    res.expected_pairs = kExpectedPairs;
    res.observed_pairs = observed;
    res.missing_pairs = missing_pairs;
    res.self_pairs = self_pairs;
    res.pair_energy_sum = static_cast<double>(energy_accum) / 1000.0;
    res.pair_hash = pair_hash;
    res.route_counts = route_counts;
    return res;
}

}  // namespace komorebi
