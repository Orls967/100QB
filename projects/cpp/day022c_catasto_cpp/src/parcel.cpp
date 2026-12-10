#include "parcel.hpp"

#include <algorithm>
#include <cmath>

namespace catasto {

ParcelRecord register_parcel(
    int parcel_id,
    const EcosystemSpec& eco,
    int cluster_id,
    const ParcelParams& params,
    Xoshiro256PP& rng,
    AreaLedger& area_ledger,
    int64_t& survey_cost_out,
    int64_t& fee_income_out,
    int64_t& duplicate_title_out) {
    ParcelRecord p{};
    p.parcel_id = parcel_id;
    p.eco_id = eco.eco_id;
    p.cluster_id = cluster_id;
    p.terrain = eco.terrain;

    double probs[4] = {0.34, 0.30, 0.18, 0.18};
    if (params.policy_id == 1) {
        probs[2] += 0.30;
        probs[0] -= 0.15;
        probs[1] -= 0.15;
    } else if (params.policy_id == 3 || params.policy_id == 8) {
        probs[3] += 0.36;
        probs[0] -= 0.18;
        probs[1] -= 0.18;
    }
    int m = rng.categorical(probs, 4);
    p.method = static_cast<SurveyMethod>(m);

    double mu = eco.base_parcel_area_mu;
    if (params.corp_area_mult > 1.0) {
        mu += std::log(params.corp_area_mult);
    }
    double raw_area = rng.lognormal(mu, 0.58);
    if (params.smallholder_share_boost > 0.0 && rng.uniform_u01() < params.smallholder_share_boost) {
        raw_area *= 0.52;
    }
    int64_t area_u = std::max<int64_t>(8, std::min<int64_t>(2500, static_cast<int64_t>(std::llround(raw_area))));
    p.area_unit = area_u;
    p.is_smallholder = (area_u <= 60);
    p.is_disputed = false;
    p.is_resolved = false;
    p.is_voided = false;
    p.boundary_error = 0.0;
    p.overlap_ratio = 0.0;
    p.overlap_area_unit = 0;

    double dup_prob = 0.015;
    if (params.data_quality_id == 2) dup_prob = 0.11;
    else if (params.data_quality_id == 1) dup_prob = 0.04;
    else if (params.data_quality_id == 3) dup_prob = 0.05;
    else if (params.data_quality_id == 4) dup_prob = 0.06;

    if (params.disturbance_id == 7) dup_prob *= 2.20;
    if (params.policy_id == 7) dup_prob *= 0.65;

    p.has_duplicate_title = (rng.uniform_u01() < std::min(0.85, dup_prob));
    if (p.has_duplicate_title) {
        duplicate_title_out += 1;
    }

    double base_survey_cost = 14.0 + 0.16 * static_cast<double>(area_u);
    if (p.method == SurveyMethod::TotalStation) base_survey_cost *= 1.18;
    else if (p.method == SurveyMethod::CommunitySketch) base_survey_cost *= 0.72;
    else if (p.method == SurveyMethod::SatelliteDrone) base_survey_cost *= 0.76;

    if (params.policy_id == 1) base_survey_cost *= 0.72;
    if (params.policy_id == 3 || params.policy_id == 8) base_survey_cost *= 0.76;
    if (params.disturbance_id == 6) base_survey_cost *= 1.25;

    survey_cost_out = std::max<int64_t>(4, static_cast<int64_t>(std::llround(base_survey_cost)));

    double base_fee = (10.0 + 0.20 * static_cast<double>(area_u)) * eco.fee_multiplier;
    if (params.policy_id == 5 && p.is_smallholder) {
        base_fee *= 0.15;  // fee waiver for smallholders
    }
    fee_income_out = std::max<int64_t>(1, static_cast<int64_t>(std::llround(base_fee)));

    area_ledger.registered_area_unit += area_u;
    area_ledger.clean_area_unit += area_u;

    return p;
}

}  // namespace catasto
