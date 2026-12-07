#pragma once

#include <cstdint>
#include <string>

namespace komorebi {

inline constexpr size_t kNumDisruptions = 10;
inline constexpr size_t kNumDemands = 9;
inline constexpr size_t kNumGridRegimes = 5;
inline constexpr size_t kNumCapacities = 4;
inline constexpr size_t kNumRules = 6;
inline constexpr size_t kNumPolicies = 9;
inline constexpr size_t kTotalScenarios =
    kNumDisruptions * kNumDemands * kNumGridRegimes * kNumCapacities * kNumRules * kNumPolicies;  // 97200
inline constexpr size_t kTotalTicks = 630;
inline constexpr size_t kSeasonTicks = 210;

enum class Disruption : uint8_t {
    D0Nominal = 0,
    D1HolidayRush = 1,
    D2HeatWave = 2,
    D3SubstationOutage = 3,
    D4ChargerFailureWave = 4,
    D5TariffSpike = 5,
    D6StormOutage = 6,
    D7FleetSurge = 7,
    D8SolarDrop = 8,
    D9CompoundHolidayHeat = 9
};

const char* DisruptionCode(Disruption d);

enum class OperatingRule : uint8_t {
    FirstCome = 0,
    ShortestWait = 1,
    LoadAware = 2,
    FairShare = 3,
    FleetPriority = 4,
    AdaptivePricing = 5
};

const char* OperatingRuleCode(OperatingRule r);
double RulePriorityScore(
    OperatingRule r,
    double wait_norm,
    double queue_len_norm,
    double feeder_headroom,
    double cluster_deficit,
    double fleet_share,
    double price_signal);

struct ScenarioParams {
    uint32_t scenario_id;
    Disruption disruption;
    uint8_t demand_regime;
    uint8_t grid_regime;
    uint8_t cap_level;
    OperatingRule rule;
    uint8_t policy;

    static ScenarioParams FromId(uint32_t id);
    std::string Code() const;
    double CapacityMultiplier() const;
    double ArrivalRate(size_t season, size_t tick) const;
    double GridSupplyFactor(size_t tick) const;
};

}  // namespace komorebi
