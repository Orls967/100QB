#include "scenarios.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace komorebi {

const char* DisruptionCode(Disruption d) {
    switch (d) {
        case Disruption::D0Nominal: return "D0_Nominal";
        case Disruption::D1HolidayRush: return "D1_HolidayRush";
        case Disruption::D2HeatWave: return "D2_HeatWave";
        case Disruption::D3SubstationOutage: return "D3_SubstationOutage";
        case Disruption::D4ChargerFailureWave: return "D4_ChargerFailureWave";
        case Disruption::D5TariffSpike: return "D5_TariffSpike";
        case Disruption::D6StormOutage: return "D6_StormOutage";
        case Disruption::D7FleetSurge: return "D7_FleetSurge";
        case Disruption::D8SolarDrop: return "D8_SolarDrop";
        default: return "D9_CompoundHolidayHeat";
    }
}

const char* OperatingRuleCode(OperatingRule r) {
    switch (r) {
        case OperatingRule::FirstCome: return "RULE_0_FirstCome";
        case OperatingRule::ShortestWait: return "RULE_1_ShortestWait";
        case OperatingRule::LoadAware: return "RULE_2_LoadAware";
        case OperatingRule::FairShare: return "RULE_3_FairShare";
        case OperatingRule::FleetPriority: return "RULE_4_FleetPriority";
        default: return "RULE_5_AdaptivePricing";
    }
}

double RulePriorityScore(
    OperatingRule r,
    double wait_norm,
    double queue_len_norm,
    double feeder_headroom,
    double cluster_deficit,
    double fleet_share,
    double price_signal) {
    switch (r) {
        case OperatingRule::FirstCome:
            return 1.9 * wait_norm + 0.25 * queue_len_norm;
        case OperatingRule::ShortestWait:
            return 2.0 * (1.0 - queue_len_norm) + 0.35 * wait_norm;
        case OperatingRule::LoadAware:
            return 1.8 * feeder_headroom + 0.40 * wait_norm;
        case OperatingRule::FairShare:
            return 1.6 * cluster_deficit + 0.45 * wait_norm;
        case OperatingRule::FleetPriority:
            return 1.7 * fleet_share + 0.35 * feeder_headroom;
        case OperatingRule::AdaptivePricing:
            return 1.4 * price_signal + 0.8 * feeder_headroom + 0.3 * wait_norm;
    }
    return 1.0;
}

ScenarioParams ScenarioParams::FromId(uint32_t id) {
    size_t rem = id;
    const uint8_t policy = static_cast<uint8_t>(rem % kNumPolicies);
    rem /= kNumPolicies;
    const OperatingRule rule = static_cast<OperatingRule>(rem % kNumRules);
    rem /= kNumRules;
    const uint8_t cap_level = static_cast<uint8_t>(rem % kNumCapacities);
    rem /= kNumCapacities;
    const uint8_t grid_regime = static_cast<uint8_t>(rem % kNumGridRegimes);
    rem /= kNumGridRegimes;
    const uint8_t demand_regime = static_cast<uint8_t>(rem % kNumDemands);
    rem /= kNumDemands;
    const Disruption disruption = static_cast<Disruption>(rem % kNumDisruptions);

    return ScenarioParams{id, disruption, demand_regime, grid_regime, cap_level, rule, policy};
}

std::string ScenarioParams::Code() const {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "sc_%05u", scenario_id);
    return std::string(buf);
}

double ScenarioParams::CapacityMultiplier() const {
    switch (cap_level) {
        case 0: return 0.78;
        case 1: return 0.94;
        case 2: return 1.12;
        default: return 1.30;
    }
}

double ScenarioParams::ArrivalRate(size_t season, size_t tick) const {
    double base = 10.5;
    switch (demand_regime) {
        case 0: base = 7.5; break;
        case 1: base = 11.5; break;
        case 2: base = 11.0 + 4.5 * std::sin(static_cast<double>(tick) * 0.26); break;
        case 3: base = ((tick % 7) >= 5) ? 15.0 : 9.5; break;
        case 4: base = (tick >= 140 && tick < 170) ? 21.0 : 9.8; break;
        case 5: base = 12.8; break;
        case 6: base = ((tick % 24) >= 18 || (tick % 24) < 6) ? 14.5 : 8.5; break;
        case 7: base = 8.8 + 2.2 * static_cast<double>(season); break;
        default: base = 13.0; break;
    }
    double mult = 1.0;
    if (disruption == Disruption::D1HolidayRush && tick >= 120 && tick < 170) {
        mult = 1.85;
    } else if (disruption == Disruption::D9CompoundHolidayHeat && tick >= 120 && tick < 170) {
        mult = 1.65;
    } else if (disruption == Disruption::D7FleetSurge && tick >= 360 && tick < 390) {
        mult = 1.55;
    }
    return base * mult;
}

double ScenarioParams::GridSupplyFactor(size_t tick) const {
    double base = 1.0;
    switch (grid_regime) {
        case 0: base = 1.28; break;
        case 1: base = 0.96; break;
        case 2: base = 1.0 + 0.18 * std::sin(static_cast<double>(tick) * 0.25); break;
        case 3: base = 0.84; break;
        default: base = 0.78; break;
    }
    double dis = 1.0;
    if (disruption == Disruption::D2HeatWave && tick >= 180 && tick < 220) {
        dis = 0.72;
    } else if (disruption == Disruption::D3SubstationOutage && tick >= 210 && tick < 250) {
        dis = 0.60;
    } else if (disruption == Disruption::D6StormOutage && tick >= 300 && tick < 330) {
        dis = 0.65;
    } else if (disruption == Disruption::D9CompoundHolidayHeat && tick >= 180 && tick < 220) {
        dis = 0.74;
    }
    return base * dis;
}

}  // namespace komorebi
