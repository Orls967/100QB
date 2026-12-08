#pragma once

#include <array>
#include <cstdint>
#include <vector>

namespace annona::scenarios {

inline constexpr int kNumDisruptions = 10;
inline constexpr int kNumDemands = 9;
inline constexpr int kNumHarvests = 5;
inline constexpr int kNumCapacities = 4;
inline constexpr int kNumRules = 6;
inline constexpr int kNumPolicies = 9;
inline constexpr int kTotalScenarios =
    kNumDisruptions * kNumDemands * kNumHarvests * kNumCapacities * kNumRules * kNumPolicies;

enum class Disruption : uint8_t {
    D0_Nominal = 0,
    D1_HarvestGlut,
    D2_DroughtShortfall,
    D3_PestOutbreak,
    D4_PortCongestion,
    D5_PriceCollapse,
    D6_FloodRoadCut,
    D7_ReliefSurge,
    D8_MoistureSpoilage,
    D9_CompoundDroughtPest
};

enum class DemandRegime : uint8_t {
    DEM_0_LowStable = 0,
    DEM_1_ModerateStable,
    DEM_2_HolidayPeak,
    DEM_3_LeanSeasonPeak,
    DEM_4_ReliefPulse,
    DEM_5_RightTailSpike,
    DEM_6_WeeklyMarketWave,
    DEM_7_SeasonalShift,
    DEM_8_ClusterCorrelated
};

enum class HarvestRegime : uint8_t {
    HRV_0_LooseStable = 0,
    HRV_1_TightStable,
    HRV_2_SeasonalHarvest,
    HRV_3_HeavyTailCropFailure,
    HRV_4_CorrelatedProducerFailure
};

enum class CapacityLevel : uint8_t {
    CAP_0_Low = 0,
    CAP_1_Baseline,
    CAP_2_Expanded,
    CAP_3_Peak
};

enum class DistributionRule : uint8_t {
    RULE_0_FirstCome = 0,
    RULE_1_OldestOrderFirst,
    RULE_2_StockAware,
    RULE_3_FairShare,
    RULE_4_SmallholderPriority,
    RULE_5_AdaptivePrice
};

enum class Policy : uint8_t {
    POL_0_Control = 0,
    POL_1_DynamicPricing,
    POL_2_ScheduledBufferRelease,
    POL_3_ExtraBufferStores,
    POL_4_ExportDepotExpansion,
    POL_5_PreOrderSystem,
    POL_6_SmallholderPriorityTrack,
    POL_7_TransportSubsidy,
    POL_8_BundlePol2Pol3
};

struct ScenarioSpec {
    int id;
    Disruption disruption;
    DemandRegime demand;
    HarvestRegime harvest;
    CapacityLevel capacity;
    DistributionRule rule;
    Policy policy;
    uint64_t seed;
    uint64_t crn_seed;
};

const char* disruption_name(Disruption d) noexcept;
const char* demand_name(DemandRegime d) noexcept;
const char* harvest_name(HarvestRegime h) noexcept;
const char* capacity_name(CapacityLevel c) noexcept;
const char* rule_name(DistributionRule r) noexcept;
const char* policy_name(Policy p) noexcept;
double capacity_multiplier(CapacityLevel c) noexcept;

ScenarioSpec decode_scenario(int id) noexcept;
std::vector<ScenarioSpec> small_grid();
std::vector<ScenarioSpec> sentinel_cells();

} // namespace annona::scenarios
