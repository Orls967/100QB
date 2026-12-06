#include "scenarios.hpp"

#include <cstdio>

namespace taxis {

const std::array<const char*, kNumDisruptions> kDisruptionNames = {{
    "D0_Nominal",
    "D1_SignalFailureCluster",
    "D2_TrackSpeedRestriction",
    "D3_TrainsetBreakdown",
    "D4_PeakSurge",
    "D5_CrewShortage",
    "D6_JunctionBlockage",
    "D7_WeatherClosure",
    "D8_DepotMaintenanceBacklog",
    "D9_CompoundSignalCrewPeak",
}};

const std::array<const char*, kNumDemands> kDemandNames = {{
    "DEMAND_0_LowSteady",
    "DEMAND_1_HighSteady",
    "DEMAND_2_TwoPeakDaily",
    "DEMAND_3_ShortSpikes",
    "DEMAND_4_RightTailBurst",
    "DEMAND_5_CommuterDominant",
    "DEMAND_6_FreightDominant",
    "DEMAND_7_DelayedPulse",
    "DEMAND_8_ClusterCorrelated",
}};

const std::array<const char*, kNumDelays> kDelayNames = {{
    "DELAY_0_NearZero",
    "DELAY_1_RareIndependent",
    "DELAY_2_CorridorClustered",
    "DELAY_3_CascadingLongRecov",
    "DELAY_4_FrequentSmallThinBuf",
}};

const std::array<const char*, kNumCaps> kCapNames = {{
    "CAP_0_Tight",
    "CAP_1_Balanced",
    "CAP_2_Buffered",
    "CAP_3_Headroom",
}};

const std::array<const char*, kNumRules> kRuleNames = {{
    "RULE_0_OnTimeFirst",
    "RULE_1_ThroughputFirst",
    "RULE_2_ConnectionProtect",
    "RULE_3_RollingStockFirst",
    "RULE_4_CrewFirst",
    "RULE_5_AdaptiveHold",
}};

const std::array<const char*, kNumPolicies> kPolicyNames = {{
    "POL_0_Control",
    "POL_1_HubSpareTrainsets",
    "POL_2_ScheduleTimeBuffer",
    "POL_3_HoldForConnections",
    "POL_4_ExpressPriority",
    "POL_5_ReliefCrewPool",
    "POL_6_FreightSlotWindow",
    "POL_7_ShortTurnAffected",
    "POL_8_SparePlusRelief",
}};

uint64_t ScenarioSpec::crn_key() const {
    return static_cast<uint64_t>(disruption) * 1000003ULL +
           static_cast<uint64_t>(demand_regime) * 100003ULL +
           static_cast<uint64_t>(delay_regime) * 10007ULL +
           static_cast<uint64_t>(cap_level) * 1009ULL +
           static_cast<uint64_t>(rule) * 101ULL +
           0x7a415819b2c3d4e5ULL;
}

std::string ScenarioSpec::label() const {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "SC_%05u", id);
    return std::string(buf);
}

PolicyConfig config_for_policy(uint8_t pol) {
    PolicyConfig cfg;
    cfg.policy_id = pol;
    switch (pol) {
        case 1: cfg.hub_spare_trainsets = true; break;
        case 2: cfg.schedule_time_buffer = true; break;
        case 3: cfg.hold_for_connections = true; break;
        case 4: cfg.express_priority = true; break;
        case 5: cfg.relief_crew_pool = true; break;
        case 6: cfg.freight_slot_window = true; break;
        case 7: cfg.short_turn_affected = true; break;
        case 8:
            cfg.hub_spare_trainsets = true;
            cfg.relief_crew_pool = true;
            break;
        default: break;
    }
    return cfg;
}

std::vector<ScenarioSpec> build_full_grid() {
    std::vector<ScenarioSpec> out;
    out.reserve(kTotalScenarios);
    uint32_t id = 0;
    for (uint8_t d = 0; d < kNumDisruptions; ++d) {
        for (uint8_t dem = 0; dem < kNumDemands; ++dem) {
            for (uint8_t del = 0; del < kNumDelays; ++del) {
                for (uint8_t c = 0; c < kNumCaps; ++c) {
                    for (uint8_t r = 0; r < kNumRules; ++r) {
                        for (uint8_t p = 0; p < kNumPolicies; ++p) {
                            ScenarioSpec sp;
                            sp.id = id++;
                            sp.disruption = d;
                            sp.demand_regime = dem;
                            sp.delay_regime = del;
                            sp.cap_level = c;
                            sp.rule = r;
                            sp.policy = p;
                            sp.is_sentinel = (dem == 1 || dem == 4) && (del == 2 || del == 3) && (c == 1) && (r == 0 || r == 2);
                            sp.seed = sp.crn_key();
                            out.push_back(sp);
                        }
                    }
                }
            }
        }
    }
    return out;
}

std::vector<ScenarioSpec> build_small_grid() {
    std::vector<ScenarioSpec> out;
    out.reserve(360);
    uint32_t id = 0;
    for (uint8_t d = 0; d < kNumDisruptions; ++d) {
        for (uint8_t c = 0; c < kNumCaps; ++c) {
            const uint8_t dem = static_cast<uint8_t>((d * 3 + c) % kNumDemands);
            const uint8_t del = static_cast<uint8_t>((d + c * 2) % kNumDelays);
            const uint8_t r = static_cast<uint8_t>((d + c) % kNumRules);
            for (uint8_t p = 0; p < kNumPolicies; ++p) {
                ScenarioSpec sp;
                sp.id = id++;
                sp.disruption = d;
                sp.demand_regime = dem;
                sp.delay_regime = del;
                sp.cap_level = c;
                sp.rule = r;
                sp.policy = p;
                sp.is_sentinel = (c == 1);
                sp.seed = sp.crn_key();
                out.push_back(sp);
            }
        }
    }
    return out;
}

} // namespace taxis
