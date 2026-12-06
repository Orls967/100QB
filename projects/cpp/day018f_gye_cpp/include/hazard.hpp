#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include "registry.hpp"
#include "rng.hpp"

namespace gye {

enum class HazardRegime : std::uint8_t {
    HAZ_0_Independent = 0,
    HAZ_1_LowCorr = 1,
    HAZ_2_ModerateCorr = 2,
    HAZ_3_HighCorr = 3,
    HAZ_4_DominantZone = 4,
    HAZ_5_SeasonalRecurring = 5,
    HAZ_6_HeavyTailLognormal = 6,
    HAZ_7_ContagiousNeighbor = 7,
    HAZ_8_SystemicAllCommodity = 8
};

struct HazardState {
    std::array<double, NUM_CLUSTERS> cluster_factor{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> tick_loss_unit{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> tick_index_loss_unit{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> tick_claims_filed{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> tick_fraud_claims{};
    double corr_accum = 0.0;
    std::size_t corr_samples = 0;
};

// Core mechanism 2 (SIM-14): SimulateCorrelatedCropLoss
void SimulateCorrelatedCropLoss(
    std::size_t tick,
    std::size_t haz_regime,
    std::size_t disruption,
    const std::array<std::int64_t, NUM_ECOSYSTEMS>& insured_value,
    const std::array<double, NUM_ECOSYSTEMS>& low_risk_share,
    Rng& rng,
    HazardState& hstate);

} // namespace gye
