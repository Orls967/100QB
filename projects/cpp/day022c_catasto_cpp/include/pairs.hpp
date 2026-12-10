#pragma once

#include "registry.hpp"

#include <cstdint>
#include <vector>

namespace catasto {

struct EntitySoA {
    std::vector<int> eco_id;
    std::vector<int> cluster_id;
    std::vector<uint8_t> terrain;
    std::vector<double> area_propensity;
    std::vector<double> survey_precision;
    std::vector<double> dispute_propensity;
    std::vector<double> fee_base;
    std::vector<uint8_t> route_matrix;  // kNumEntities * kNumEntities
};

struct PairWorkerBuffer {
    std::vector<uint64_t> bitmap;
    std::vector<uint64_t> route_counts;
    double score_sum = 0.0;
    double score_sq_sum = 0.0;
    uint64_t observed_pairs = 0;
    uint64_t missing_pairs = 0;
    uint64_t self_pairs = 0;

    void init();
    void clear_for_scenario();
};

struct PairAuditResult {
    uint64_t expected_pairs;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    double mean_pair_score;
    double std_pair_score;
    uint64_t route_counts[6];
};

EntitySoA build_entity_soa(const CadastralRegistry& reg);

PairAuditResult evaluate_all_pairs(
    const EntitySoA& soa,
    PairWorkerBuffer& buf,
    uint32_t scenario_id,
    double scenario_overlap_scale,
    int inject_hole_i = -1,
    int inject_hole_j = -1);

}  // namespace catasto
