#include "scenarios.hpp"

namespace annona::scenarios {

namespace {
constexpr std::array<const char*, kNumDisruptions> kDisruptionNames = {
    "D0_Nominal",
    "D1_HarvestGlut",
    "D2_DroughtShortfall",
    "D3_PestOutbreak",
    "D4_PortCongestion",
    "D5_PriceCollapse",
    "D6_FloodRoadCut",
    "D7_ReliefSurge",
    "D8_MoistureSpoilage",
    "D9_CompoundDroughtPest"
};

constexpr std::array<const char*, kNumDemands> kDemandNames = {
    "DEM_0_LowStable",
    "DEM_1_ModerateStable",
    "DEM_2_HolidayPeak",
    "DEM_3_LeanSeasonPeak",
    "DEM_4_ReliefPulse",
    "DEM_5_RightTailSpike",
    "DEM_6_WeeklyMarketWave",
    "DEM_7_SeasonalShift",
    "DEM_8_ClusterCorrelated"
};

constexpr std::array<const char*, kNumHarvests> kHarvestNames = {
    "HRV_0_LooseStable",
    "HRV_1_TightStable",
    "HRV_2_SeasonalHarvest",
    "HRV_3_HeavyTailCropFailure",
    "HRV_4_CorrelatedProducerFailure"
};

constexpr std::array<const char*, kNumCapacities> kCapacityNames = {
    "CAP_0_Low",
    "CAP_1_Baseline",
    "CAP_2_Expanded",
    "CAP_3_Peak"
};

constexpr std::array<const char*, kNumRules> kRuleNames = {
    "RULE_0_FirstCome",
    "RULE_1_OldestOrderFirst",
    "RULE_2_StockAware",
    "RULE_3_FairShare",
    "RULE_4_SmallholderPriority",
    "RULE_5_AdaptivePrice"
};

constexpr std::array<const char*, kNumPolicies> kPolicyNames = {
    "POL_0_Control",
    "POL_1_DynamicPricing",
    "POL_2_ScheduledBufferRelease",
    "POL_3_ExtraBufferStores",
    "POL_4_ExportDepotExpansion",
    "POL_5_PreOrderSystem",
    "POL_6_SmallholderPriorityTrack",
    "POL_7_TransportSubsidy",
    "POL_8_BundlePol2Pol3"
};

constexpr std::array<double, kNumCapacities> kCapMultipliers = {0.75, 1.00, 1.28, 1.56};
} // namespace

const char* disruption_name(Disruption d) noexcept { return kDisruptionNames[static_cast<int>(d)]; }
const char* demand_name(DemandRegime d) noexcept { return kDemandNames[static_cast<int>(d)]; }
const char* harvest_name(HarvestRegime h) noexcept { return kHarvestNames[static_cast<int>(h)]; }
const char* capacity_name(CapacityLevel c) noexcept { return kCapacityNames[static_cast<int>(c)]; }
const char* rule_name(DistributionRule r) noexcept { return kRuleNames[static_cast<int>(r)]; }
const char* policy_name(Policy p) noexcept { return kPolicyNames[static_cast<int>(p)]; }
double capacity_multiplier(CapacityLevel c) noexcept { return kCapMultipliers[static_cast<int>(c)]; }

ScenarioSpec decode_scenario(int id) noexcept {
    int rem = id;
    auto pol = static_cast<Policy>(rem % kNumPolicies);
    rem /= kNumPolicies;
    auto rule = static_cast<DistributionRule>(rem % kNumRules);
    rem /= kNumRules;
    auto cap = static_cast<CapacityLevel>(rem % kNumCapacities);
    rem /= kNumCapacities;
    auto hrv = static_cast<HarvestRegime>(rem % kNumHarvests);
    rem /= kNumHarvests;
    auto dem = static_cast<DemandRegime>(rem % kNumDemands);
    rem /= kNumDemands;
    auto dis = static_cast<Disruption>(rem % kNumDisruptions);

    uint64_t crn_cell = static_cast<uint64_t>(id / kNumPolicies);
    uint64_t crn_seed = ((crn_cell + 1ULL) * 0x9e3779b97f4a7c15ULL) ^ 0x20b0a990a0000001ULL;
    uint64_t seed = crn_seed ^ (static_cast<uint64_t>(pol) * 0xbf58476d1ce4e5b9ULL);

    return ScenarioSpec{id, dis, dem, hrv, cap, rule, pol, seed, crn_seed};
}

std::vector<ScenarioSpec> small_grid() {
    std::vector<ScenarioSpec> out;
    out.reserve(90);
    for (int cell = 0; cell < 10; ++cell) {
        int dis = cell % kNumDisruptions;
        int dem = cell % kNumDemands;
        int hrv = cell % kNumHarvests;
        int cap = cell % kNumCapacities;
        int rule = cell % kNumRules;
        int base_id = ((((dis * kNumDemands + dem) * kNumHarvests + hrv) * kNumCapacities + cap) * kNumRules + rule) * kNumPolicies;
        for (int p = 0; p < kNumPolicies; ++p) {
            out.push_back(decode_scenario(base_id + p));
        }
    }
    return out;
}

std::vector<ScenarioSpec> sentinel_cells() {
    std::vector<ScenarioSpec> out;
    out.reserve(40 * kNumPolicies);
    for (int d = 0; d < kNumDisruptions; ++d) {
        for (int rep = 0; rep < 4; ++rep) {
            int dem = (d + rep * 2) % kNumDemands;
            int hrv = (d + rep) % kNumHarvests;
            int cap = rep % kNumCapacities;
            int rule = (d + rep) % kNumRules;
            int base_id = ((((d * kNumDemands + dem) * kNumHarvests + hrv) * kNumCapacities + cap) * kNumRules + rule) * kNumPolicies;
            for (int p = 0; p < kNumPolicies; ++p) {
                out.push_back(decode_scenario(base_id + p));
            }
        }
    }
    return out;
}

} // namespace annona::scenarios
