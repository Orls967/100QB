#include "scenarios.hpp"

namespace agora {

static constexpr const char* kDisruptions[kNumDisruptions] = {
    "D0_Nominal",
    "D1_FestivalCrowd",
    "D2_RainStorm",
    "D3_PermitCrackdown",
    "D4_SupplierDisruption",
    "D5_FeeIncrease",
    "D6_FireClosure",
    "D7_CompetingMall",
    "D8_PowerOutage",
    "D9_CompoundCrowdRain",
};

static constexpr const char* kFootRegimes[kNumFootRegimes] = {
    "FOOT_0_QuietSteady",
    "FOOT_1_ModerateSteady",
    "FOOT_2_DailyPeak",
    "FOOT_3_WeekendPeak",
    "FOOT_4_FestivalPulse",
    "FOOT_5_RightTailSurge",
    "FOOT_6_NightPattern",
    "FOOT_7_SeasonShift",
    "FOOT_8_LaneCorrelated",
};

static constexpr const char* kPermitRegimes[kNumPermitRegimes] = {
    "PERMIT_0_Lenient",
    "PERMIT_1_Moderate",
    "PERMIT_2_PeriodicStrict",
    "PERMIT_3_SporadicTail",
    "PERMIT_4_ClusterCorrelated",
};

static constexpr const char* kCapLevels[kNumCapLevels] = {
    "CAP_0_Constrained",
    "CAP_1_Moderate",
    "CAP_2_Enhanced",
    "CAP_3_HighReserve",
};

static constexpr const char* kRules[kNumRules] = {
    "RULE_0_RevenueFirst",
    "RULE_1_FairnessFirst",
    "RULE_2_TurnoverFirst",
    "RULE_3_SafetyFirst",
    "RULE_4_LegalFirst",
    "RULE_5_AdaptiveAllocation",
};

static constexpr const char* kPolicies[kNumPolicies] = {
    "POL_0_Control",
    "POL_1_LotterySlots",
    "POL_2_ShiftRotation",
    "POL_3_StrictEnforcement",
    "POL_4_DynamicFees",
    "POL_5_RainCanopies",
    "POL_6_ExtendedNightHours",
    "POL_7_AssociationSupport",
    "POL_8_ComboRotationCanopies",
};

const char* DisruptionName(std::size_t idx) { return kDisruptions[idx % kNumDisruptions]; }
const char* FootRegimeName(std::size_t idx) { return kFootRegimes[idx % kNumFootRegimes]; }
const char* PermitRegimeName(std::size_t idx) { return kPermitRegimes[idx % kNumPermitRegimes]; }
const char* CapLevelName(std::size_t idx) { return kCapLevels[idx % kNumCapLevels]; }
const char* RuleName(std::size_t idx) { return kRules[idx % kNumRules]; }
const char* PolicyName(std::size_t idx) { return kPolicies[idx % kNumPolicies]; }

CapacitySpec GetCapacitySpec(std::size_t cap_level) {
    switch (cap_level) {
        case 0: return CapacitySpec{80, 120, 10, 40, 30, 50};
        case 1: return CapacitySpec{110, 165, 16, 45, 34, 65};
        case 2: return CapacitySpec{145, 215, 22, 50, 38, 82};
        default: return CapacitySpec{185, 270, 30, 55, 42, 100};
    }
}

ScenarioConfig DecodeScenario(std::size_t scenario_id) {
    const std::size_t policy = scenario_id % kNumPolicies;
    std::size_t rem = scenario_id / kNumPolicies;
    const std::size_t rule = rem % kNumRules;
    rem /= kNumRules;
    const std::size_t cap_level = rem % kNumCapLevels;
    rem /= kNumCapLevels;
    const std::size_t permit_regime = rem % kNumPermitRegimes;
    rem /= kNumPermitRegimes;
    const std::size_t foot_regime = rem % kNumFootRegimes;
    const std::size_t disruption = rem / kNumFootRegimes;
    const std::size_t crn_base_id = scenario_id / kNumPolicies;
    return ScenarioConfig{
        scenario_id,
        crn_base_id,
        disruption,
        foot_regime,
        permit_regime,
        cap_level,
        rule,
        policy,
        (crn_base_id % 1200 == 0),
    };
}

uint64_t CrnSeed(std::size_t crn_base_id) {
    return 0x8d42a1b79e0c5327ULL ^ (static_cast<uint64_t>(crn_base_id) * 0x9e3779b97f4a7c15ULL);
}

std::vector<std::size_t> BuildSmallGrid() {
    std::vector<std::size_t> out;
    out.reserve(90);
    // 10 CRN base cells covering D0, D2, D3_PermitCrackdown, D4, D6, D9 x 9 policies = 90
    const std::size_t bases[10] = {0, 18, 60, 2400, 3600, 3618, 4800, 7200, 8400, 9600};
    for (std::size_t b : bases) {
        for (std::size_t p = 0; p < kNumPolicies; ++p) {
            out.push_back(b * kNumPolicies + p);
        }
    }
    return out;
}

} // namespace agora
