#include "scenarios.hpp"

namespace clepsydra {

static const char* kDisruptions[NUM_DISRUPTIONS] = {
    "D0_Nominal", "D1_TourismPeak", "D2_DroughtRainFail", "D3_EnergyPriceSpike",
    "D4_MembraneFouling", "D5_PowerOutage", "D6_BrineOutfallLimit", "D7_PipeBurst",
    "D8_QualityEvent", "D9_CompoundPeakOutage"
};

static const char* kDemands[NUM_DEMAND_REGIMES] = {
    "DEMAND_0_LowSteady", "DEMAND_1_MedSteady", "DEMAND_2_TourismSeasonal",
    "DEMAND_3_BimodalPeaks", "DEMAND_4_ShortHolidayPulse", "DEMAND_5_RightTailSpike",
    "DEMAND_6_AgriSeasonal", "DEMAND_7_IndustrialStepped", "DEMAND_8_ClusterCorrelated"
};

static const char* kEnergies[NUM_ENERGY_REGIMES] = {
    "ENERGY_0_CheapGrid", "ENERGY_1_ExpensiveGrid", "ENERGY_2_SolarDiurnal",
    "ENERGY_3_SolarWindFluct", "ENERGY_4_ClusterCorrelated"
};

static const char* kCaps[NUM_CAP_LEVELS] = {
    "CAP_0_Constrained", "CAP_1_Moderate", "CAP_2_Enhanced", "CAP_3_HighReserve"
};

static const char* kRules[NUM_RULES] = {
    "RULE_0_ShortageFirst", "RULE_1_EnergyCostFirst", "RULE_2_BrineLimitFirst",
    "RULE_3_ReuseFirst", "RULE_4_TierPriority", "RULE_5_AdaptiveDispatch"
};

static const char* kPolicies[NUM_POLICIES] = {
    "POL_0_Control", "POL_1_LargerTanks", "POL_2_ReuseExpansion",
    "POL_3_RenewableSchedule", "POL_4_BrineTreatment", "POL_5_TieredTariff",
    "POL_6_PreventiveMaintenance", "POL_7_TankerEmergency", "POL_8_ComboTankReuse"
};

CapacitySpec capacity_spec(std::size_t cap_level) {
    switch (cap_level) {
        case 0: return CapacitySpec{140, 900, 110, 220, 45};
        case 1: return CapacitySpec{195, 1300, 155, 310, 68};
        case 2: return CapacitySpec{260, 1800, 205, 420, 95};
        default: return CapacitySpec{340, 2400, 270, 560, 130};
    }
}

ScenarioParams decode_scenario(std::size_t scenario_id) {
    const std::size_t policy = scenario_id % NUM_POLICIES;
    const std::size_t r0 = scenario_id / NUM_POLICIES;
    const std::size_t rule = r0 % NUM_RULES;
    const std::size_t r1 = r0 / NUM_RULES;
    const std::size_t cap_level = r1 % NUM_CAP_LEVELS;
    const std::size_t r2 = r1 / NUM_CAP_LEVELS;
    const std::size_t energy_regime = r2 % NUM_ENERGY_REGIMES;
    const std::size_t r3 = r2 / NUM_ENERGY_REGIMES;
    const std::size_t demand_regime = r3 % NUM_DEMAND_REGIMES;
    const std::size_t disruption = r3 / NUM_DEMAND_REGIMES;
    const std::size_t crn_base = scenario_id / NUM_POLICIES;
    const bool is_sent = (scenario_id % 1080 == 0) ||
        (disruption <= 2 && demand_regime == 2 && energy_regime == 2 && cap_level == 1 && rule == 0);
    return ScenarioParams{scenario_id, disruption, demand_regime, energy_regime, cap_level, rule, policy, crn_base, is_sent};
}

std::uint64_t crn_seed(std::size_t crn_base_id) {
    return (static_cast<std::uint64_t>(crn_base_id) + 1ULL) * 0xD6E8FEB86659FD93ULL ^ 0xA5A55A5A12345678ULL;
}

std::vector<std::size_t> small_grid() {
    std::vector<std::size_t> ids;
    ids.reserve(90);
    for (std::size_t d = 0; d < 5; ++d) {
        for (std::size_t p = 0; p < NUM_POLICIES; ++p) {
            const std::size_t sid =
                ((((d * NUM_DEMAND_REGIMES + (d % 3)) * NUM_ENERGY_REGIMES + (d % 2)) * NUM_CAP_LEVELS + 1) * NUM_RULES + (d % NUM_RULES)) * NUM_POLICIES + p;
            ids.push_back(sid);
        }
    }
    for (std::size_t dm = 0; dm < 5; ++dm) {
        for (std::size_t p = 0; p < NUM_POLICIES; ++p) {
            const std::size_t sid =
                ((((5 * NUM_DEMAND_REGIMES + dm) * NUM_ENERGY_REGIMES + (dm % NUM_ENERGY_REGIMES)) * NUM_CAP_LEVELS + (dm % NUM_CAP_LEVELS)) * NUM_RULES + (dm % NUM_RULES)) * NUM_POLICIES + p;
            ids.push_back(sid);
        }
    }
    return ids;
}

const char* disruption_name(std::size_t d) { return d < NUM_DISRUPTIONS ? kDisruptions[d] : "D0"; }
const char* demand_regime_name(std::size_t d) { return d < NUM_DEMAND_REGIMES ? kDemands[d] : "DEMAND_0"; }
const char* energy_regime_name(std::size_t e) { return e < NUM_ENERGY_REGIMES ? kEnergies[e] : "ENERGY_0"; }
const char* cap_level_name(std::size_t c) { return c < NUM_CAP_LEVELS ? kCaps[c] : "CAP_0"; }
const char* rule_name(std::size_t r) { return r < NUM_RULES ? kRules[r] : "RULE_0"; }
const char* policy_name(std::size_t p) { return p < NUM_POLICIES ? kPolicies[p] : "POL_0"; }

} // namespace clepsydra
