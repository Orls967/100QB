#include "pairs.hpp"
#include <algorithm>

namespace allmend {

PairAuditResult EvaluateAllPairs(
    const Registry& reg,
    WorkerScratch& ws,
    uint64_t scenario_id,
    double depletion_ratio,
    int hole_i,
    int hole_j
) {
    std::fill(ws.bitmap.begin(), ws.bitmap.end(), 0ULL);
    ws.route_counts.fill(0);

    const int n = NUM_ENTITIES;
    const double* fcap = reg.ent_forage_cap.data();
    const double* tsens = reg.ent_trample_sens.data();
    const uint8_t* rmat = reg.route_matrix.data();
    uint64_t* bm = ws.bitmap.data();

    int64_t observed = 0;
    double score = 0.0;
    const uint64_t sc_mix = (scenario_id + 1ULL) * 0x94d049bb133111ebULL;

    for (int i = 0; i < n; ++i) {
        const size_t ibase = static_cast<size_t>(i) * n;
        const uint64_t imix = (static_cast<uint64_t>(i) + 1ULL) * 0x9e3779b97f4a7c15ULL ^ sc_mix;
        const double ci = fcap[i];
        const double ti = tsens[i];

        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            if (i == hole_i && j == hole_j) continue;

            const size_t idx = ibase + static_cast<size_t>(j);
            bm[idx >> 6] |= (1ULL << (idx & 63U));
            ++observed;

            const uint8_t rk = rmat[idx];
            ws.route_counts[rk]++;

            uint64_t z = (imix ^ (static_cast<uint64_t>(j) + 1ULL) * 0xbf58476d1ce4e5b9ULL) + 0x9e3779b97f4a7c15ULL;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            const uint64_t h = z ^ (z >> 31);
            const double noise = static_cast<double>(h >> 11) * (1.0 / 9007199254740992.0) * 2.0 - 1.0;

            const double cap_diff = (ci - fcap[j]) * 0.001;
            const double sens_term = (ti + tsens[j]) * depletion_ratio;
            if (rk == static_cast<uint8_t>(RouteKind::NoProcessRoute)) {
                score += (cap_diff * 0.05 + noise * 0.02);
            } else {
                score += (cap_diff + sens_term * 0.14 + noise * 0.1);
            }
        }
    }

    int64_t missing = 0;
    int64_t self_pairs = 0;
    for (int i = 0; i < n; ++i) {
        const size_t ibase = static_cast<size_t>(i) * n;
        const size_t diag = ibase + static_cast<size_t>(i);
        if ((bm[diag >> 6] & (1ULL << (diag & 63U))) != 0ULL) {
            ++self_pairs;
        }
        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            const size_t idx = ibase + static_cast<size_t>(j);
            if ((bm[idx >> 6] & (1ULL << (idx & 63U))) == 0ULL) {
                ++missing;
            }
        }
    }

    return {
        DIRECTED_PAIRS,
        observed,
        missing,
        self_pairs,
        ws.route_counts[static_cast<size_t>(RouteKind::RotationLink)],
        ws.route_counts[static_cast<size_t>(RouteKind::BorderTrespass)],
        ws.route_counts[static_cast<size_t>(RouteKind::NoProcessRoute)],
        score * 1e-6 + depletion_ratio * 0.01
    };
}

} // namespace allmend
