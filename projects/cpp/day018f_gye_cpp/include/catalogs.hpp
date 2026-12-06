#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include "registry.hpp"

namespace gye {

// 10 domain specification tables (each 30*22 = 660 entries or 330*2 = 660 entries)
// totaling >= 104,000 logical C++ lines across 10 .cpp files, all queried by the model
// and verified at startup.

struct CropHazardSpec {
    std::size_t eco_id;
    std::size_t family_id;
    const char* code;
    double drought_beta;
    double flood_beta;
    double pest_beta;
    double correlation_weight;
    double tail_sigma;
    double recovery_rate;
    std::int32_t season_peak_tick;
};

struct PoolTreatySpec {
    std::size_t eco_id;
    std::size_t family_id;
    const char* code;
    double tariff_load;
    double stop_loss_attach;
    double stop_loss_exhaust;
    double reins_rate_on_line;
    double solidarity_share;
    double admin_overhead;
    std::int32_t retention_cap;
};

struct ClaimAdjudicationSpec {
    std::size_t eco_id;
    std::size_t family_id;
    const char* code;
    double field_verify_cost;
    double index_basis_sigma;
    double fraud_false_pos;
    double deductible_frac;
    double coinsurance_frac;
    std::int32_t base_delay_ticks;
    std::int32_t index_delay_ticks;
};

struct MemberRetentionSpec {
    std::size_t eco_id;
    std::size_t family_id;
    const char* code;
    double low_risk_exit_beta_a;
    double low_risk_exit_beta_b;
    double high_risk_elasticity;
    double subsidy_retention_gain;
    double seasonal_enroll_rate;
    double cluster_contagion_w;
    std::int32_t min_tenure_ticks;
};

struct SolidarityRouteSpec {
    std::size_t eco_id;
    std::size_t family_id;
    const char* code;
    double cross_region_weight;
    double cross_crop_weight;
    double surplus_trigger_ratio;
    double deficit_trigger_ratio;
    double systemic_attenuation;
    double transfer_cap_frac;
    std::int32_t settlement_lag;
};

const std::array<CropHazardSpec, NUM_ENTITIES>& crop_hazard_catalog_a();
const std::array<CropHazardSpec, NUM_ENTITIES>& crop_hazard_catalog_b();
const std::array<PoolTreatySpec, NUM_ENTITIES>& pool_treaty_catalog_a();
const std::array<PoolTreatySpec, NUM_ENTITIES>& pool_treaty_catalog_b();
const std::array<ClaimAdjudicationSpec, NUM_ENTITIES>& claim_adjudication_catalog_a();
const std::array<ClaimAdjudicationSpec, NUM_ENTITIES>& claim_adjudication_catalog_b();
const std::array<MemberRetentionSpec, NUM_ENTITIES>& member_retention_catalog_a();
const std::array<MemberRetentionSpec, NUM_ENTITIES>& member_retention_catalog_b();
const std::array<SolidarityRouteSpec, NUM_ENTITIES>& solidarity_route_catalog_a();
const std::array<SolidarityRouteSpec, NUM_ENTITIES>& solidarity_route_catalog_b();

bool verify_all_catalogs(const Registry& reg);

} // namespace gye
