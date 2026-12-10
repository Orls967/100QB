#pragma once

#include "registry.hpp"
#include "rng.hpp"

#include <cstdint>
#include <vector>

namespace catasto {

enum class SurveyMethod : uint8_t {
    ChainTape = 0,
    TotalStation = 1,
    CommunitySketch = 2,
    SatelliteDrone = 3
};

struct ParcelRecord {
    int parcel_id;
    int eco_id;
    int cluster_id;
    TerrainKind terrain;
    SurveyMethod method;
    int64_t area_unit;
    bool is_smallholder;
    bool has_duplicate_title;
    bool is_disputed;
    bool is_resolved;
    bool is_voided;
    double boundary_error;
    double overlap_ratio;
    int64_t overlap_area_unit;
};

struct AreaLedger {
    int64_t registered_area_unit = 0;
    int64_t clean_area_unit = 0;
    int64_t disputed_open_area_unit = 0;
    int64_t resolved_area_unit = 0;
    int64_t voided_area_unit = 0;

    int64_t residual() const {
        return registered_area_unit - (clean_area_unit + disputed_open_area_unit + resolved_area_unit + voided_area_unit);
    }
};

struct ParcelParams {
    double arrival_mult;
    double smallholder_share_boost;
    double corp_area_mult;
    int policy_id;
    int data_quality_id;
    int disturbance_id;
};

ParcelRecord register_parcel(
    int parcel_id,
    const EcosystemSpec& eco,
    int cluster_id,
    const ParcelParams& params,
    Xoshiro256PP& rng,
    AreaLedger& area_ledger,
    int64_t& survey_cost_out,
    int64_t& fee_income_out,
    int64_t& duplicate_title_out);

}  // namespace catasto
