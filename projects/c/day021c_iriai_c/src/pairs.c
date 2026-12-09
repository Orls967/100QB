#include "pairs.h"
#include <string.h>

IriaiPairAudit iriai_evaluate_all_pairs(
    const IriaiRegistry* reg,
    IriaiWorkerScratch* ws,
    uint64_t scenario_id,
    double depletion_ratio,
    int hole_i,
    int hole_j
) {
    memset(ws->bitmap, 0, sizeof(ws->bitmap));
    memset(ws->route_counts, 0, sizeof(ws->route_counts));

    const int n = IRIAI_NUM_ENTITIES;
    const double* wcap = reg->ent_wood_cap;
    const double* prisk = reg->ent_poach_risk;
    const uint8_t* rmat = reg->route_matrix;
    uint64_t* bm = ws->bitmap;

    int64_t observed = 0;
    double score = 0.0;
    const uint64_t sc_mix = (scenario_id + 1ULL) * 0x94d049bb133111ebULL;

    for (int i = 0; i < n; ++i) {
        const size_t ibase = (size_t)i * (size_t)n;
        const uint64_t imix = ((uint64_t)i + 1ULL) * 0x9e3779b97f4a7c15ULL ^ sc_mix;
        const double ci = wcap[i];
        const double ri = prisk[i];

        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            if (i == hole_i && j == hole_j) continue;

            const size_t idx = ibase + (size_t)j;
            bm[idx >> 6] |= (1ULL << (idx & 63U));
            ++observed;

            const uint8_t rk = rmat[idx];
            ws->route_counts[rk]++;

            uint64_t z = (imix ^ ((uint64_t)j + 1ULL) * 0xbf58476d1ce4e5b9ULL) + 0x9e3779b97f4a7c15ULL;
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            const uint64_t h = z ^ (z >> 31);
            const double noise = (double)(h >> 11) * (1.0 / 9007199254740992.0) * 2.0 - 1.0;

            const double cap_diff = (ci - wcap[j]) * 0.001;
            const double risk_term = (ri + prisk[j]) * depletion_ratio;
            if (rk == IRIAI_ROUTE_NONE) {
                score += (cap_diff * 0.05 + noise * 0.02);
            } else {
                score += (cap_diff + risk_term * 0.14 + noise * 0.1);
            }
        }
    }

    int64_t missing = 0;
    int64_t self_pairs = 0;
    for (int i = 0; i < n; ++i) {
        const size_t ibase = (size_t)i * (size_t)n;
        const size_t diag = ibase + (size_t)i;
        if ((bm[diag >> 6] & (1ULL << (diag & 63U))) != 0ULL) ++self_pairs;
        for (int j = 0; j < n; ++j) {
            if (i == j) continue;
            const size_t idx = ibase + (size_t)j;
            if ((bm[idx >> 6] & (1ULL << (idx & 63U))) == 0ULL) ++missing;
        }
    }

    return (IriaiPairAudit){
        IRIAI_DIRECTED_PAIRS,
        observed,
        missing,
        self_pairs,
        ws->route_counts[IRIAI_ROUTE_HARVEST_QUOTA],
        ws->route_counts[IRIAI_ROUTE_PATROL],
        ws->route_counts[IRIAI_ROUTE_NONE],
        score * 1e-6 + depletion_ratio * 0.01
    };
}
