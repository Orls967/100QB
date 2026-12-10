#include "pairs.hpp"
#include "rng.hpp"

#include <algorithm>
#include <cmath>

namespace catasto {

static constexpr std::size_t kBitmapWords = (kNumEntities * kNumEntities + 63) / 64;

void PairWorkerBuffer::init() {
    bitmap.assign(kBitmapWords, 0ULL);
    route_counts.assign(6, 0ULL);
    score_sum = 0.0;
    score_sq_sum = 0.0;
    observed_pairs = 0;
    missing_pairs = 0;
    self_pairs = 0;
}

void PairWorkerBuffer::clear_for_scenario() {
    std::fill(bitmap.begin(), bitmap.end(), 0ULL);
    std::fill(route_counts.begin(), route_counts.end(), 0ULL);
    score_sum = 0.0;
    score_sq_sum = 0.0;
    observed_pairs = 0;
    missing_pairs = 0;
    self_pairs = 0;
}

EntitySoA build_entity_soa(const CadastralRegistry& reg) {
    EntitySoA soa;
    soa.eco_id.resize(kNumEntities);
    soa.cluster_id.resize(kNumEntities);
    soa.terrain.resize(kNumEntities);
    soa.area_propensity.resize(kNumEntities);
    soa.survey_precision.resize(kNumEntities);
    soa.dispute_propensity.resize(kNumEntities);
    soa.fee_base.resize(kNumEntities);
    soa.route_matrix.resize(static_cast<std::size_t>(kNumEntities) * kNumEntities, 0);

    for (int i = 0; i < kNumEntities; ++i) {
        const EntitySpec& e = reg.entities[i];
        soa.eco_id[i] = e.eco_id;
        soa.cluster_id[i] = e.cluster_id;
        soa.terrain[i] = static_cast<uint8_t>(e.terrain);
        soa.area_propensity[i] = e.area_propensity;
        soa.survey_precision[i] = e.survey_precision;
        soa.dispute_propensity[i] = e.dispute_propensity;
        soa.fee_base[i] = e.fee_base;
    }

    for (int i = 0; i < kNumEntities; ++i) {
        for (int j = 0; j < kNumEntities; ++j) {
            if (i == j) continue;
            int rk = classify_route_kind(reg, i, j);
            soa.route_matrix[static_cast<std::size_t>(i) * kNumEntities + j] = static_cast<uint8_t>(rk);
        }
    }
    return soa;
}

PairAuditResult evaluate_all_pairs(
    const EntitySoA& soa,
    PairWorkerBuffer& buf,
    uint32_t scenario_id,
    double scenario_overlap_scale,
    int inject_hole_i,
    int inject_hole_j) {
    buf.clear_for_scenario();

    const double* __restrict area_p = soa.area_propensity.data();
    const double* __restrict prec_p = soa.survey_precision.data();
    const double* __restrict disp_p = soa.dispute_propensity.data();
    const uint8_t* __restrict rmat = soa.route_matrix.data();
    uint64_t* __restrict bmap = buf.bitmap.data();
    uint64_t* __restrict rcnt = buf.route_counts.data();

    double sum_s = 0.0;
    double sum_sq = 0.0;
    uint64_t obs = 0;

    static constexpr double kRouteWeight[6] = {0.05, 1.00, 0.72, 0.85, 0.65, 0.90};

    for (int i = 0; i < kNumEntities; ++i) {
        const double ai = area_p[i];
        const double pi = prec_p[i];
        const double di = disp_p[i];
        const std::size_t row_off = static_cast<std::size_t>(i) * kNumEntities;

        for (int j = 0; j < kNumEntities; ++j) {
            if (i == j) continue;
            if (i == inject_hole_i && j == inject_hole_j) continue;

            const std::size_t bit_idx = row_off + static_cast<std::size_t>(j);
            bmap[bit_idx >> 6] |= (1ULL << (bit_idx & 63));

            const uint8_t rk = rmat[bit_idx];
            rcnt[rk] += 1ULL;

            const double base = (di + disp_p[j]) * (ai / (pi + prec_p[j])) * kRouteWeight[rk] * scenario_overlap_scale;
            const double noise = pair_hash_noise(static_cast<uint32_t>(i), static_cast<uint32_t>(j), scenario_id);
            const double val = base + noise;
            sum_s += val;
            sum_sq += val * val;
            ++obs;
        }
    }

    uint64_t missing = 0;
    uint64_t self_p = 0;
    for (int i = 0; i < kNumEntities; ++i) {
        const std::size_t row_off = static_cast<std::size_t>(i) * kNumEntities;
        const std::size_t diag_idx = row_off + static_cast<std::size_t>(i);
        if ((bmap[diag_idx >> 6] & (1ULL << (diag_idx & 63))) != 0ULL) {
            ++self_p;
        }
        for (int j = 0; j < kNumEntities; ++j) {
            if (i == j) continue;
            const std::size_t bit_idx = row_off + static_cast<std::size_t>(j);
            if ((bmap[bit_idx >> 6] & (1ULL << (bit_idx & 63))) == 0ULL) {
                ++missing;
            }
        }
    }

    buf.observed_pairs = obs;
    buf.missing_pairs = missing;
    buf.self_pairs = self_p;
    buf.score_sum = sum_s;
    buf.score_sq_sum = sum_sq;

    PairAuditResult res{};
    res.expected_pairs = kExpectedDirectedPairs;
    res.observed_pairs = obs;
    res.missing_pairs = missing;
    res.self_pairs = self_p;
    const double n_d = obs > 0 ? static_cast<double>(obs) : 1.0;
    res.mean_pair_score = sum_s / n_d;
    double var = (sum_sq / n_d) - (res.mean_pair_score * res.mean_pair_score);
    res.std_pair_score = var > 0.0 ? std::sqrt(var) : 0.0;
    for (int k = 0; k < 6; ++k) {
        res.route_counts[k] = rcnt[k];
    }
    return res;
}

}  // namespace catasto
