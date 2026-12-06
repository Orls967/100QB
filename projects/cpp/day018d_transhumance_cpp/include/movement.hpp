#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "registry.hpp"
#include "rng.hpp"

namespace transhumance {

enum class MigrationRegime : int {
    Migr0Sedentary = 0,
    Migr1SingleSeason = 1,
    Migr2Bimodal = 2,
    Migr3ShortPulse = 3,
    Migr4RightTail = 4,
    Migr5WaterFollow = 5,
    Migr6Intermittent = 6,
    Migr7DelayedPulse = 7,
    Migr8ClusterCorrelated = 8,
};
constexpr std::size_t NUM_MIGR_REGIMES = 9;

enum class TrafficRegime : int {
    Traffic0LowStable = 0,
    Traffic1DailyPeak = 1,
    Traffic2HighStable = 2,
    Traffic3WeekendSurge = 3,
    Traffic4ClusterCorrelated = 4,
};
constexpr std::size_t NUM_TRAFFIC_REGIMES = 5;

enum class CapacityLevel : int {
    Cap0Tight = 0,
    Cap1Baseline = 1,
    Cap2Expanded = 2,
    Cap3Abundant = 3,
};
constexpr std::size_t NUM_CAP_LEVELS = 4;

enum class OperationRule : int {
    Rule0ConnectivityFirst = 0,
    Rule1SafetyFirst = 1,
    Rule2CostFirst = 2,
    Rule3TrafficFirst = 3,
    Rule4HabitatFirst = 4,
    Rule5AdaptiveClosure = 5,
};
constexpr std::size_t NUM_RULES = 6;

enum class DisruptionProfile : int {
    D0Nominal = 0,
    D1SeasonalMigrationPulse = 1,
    D2TrafficSurge = 2,
    D3StructureBlocked = 3,
    D4HabitatClearing = 4,
    D5FenceBreach = 5,
    D6DroughtWaterShift = 6,
    D7FireClosure = 7,
    D8ConstructionDetour = 8,
    D9CompoundPulseTrafficBlock = 9,
};
constexpr std::size_t NUM_DISRUPTIONS = 10;

enum class PolicyId : int {
    Pol0Control = 0,
    Pol1WildlifeBridge = 1,
    Pol2RoadFence = 2,
    Pol3SpeedZone = 3,
    Pol4StepStones = 4,
    Pol5SeasonalClosure = 5,
    Pol6UnderpassCulvert = 6,
    Pol7LandownerAgreement = 7,
    Pol8ComboBridgeFence = 8,
};
constexpr std::size_t NUM_POLICIES = 9;

struct EcoCorridorState {
    std::size_t eco_id = 0;
    std::size_t cluster_id = 0;
    std::int64_t animals = 0;
    std::int64_t crossing_cap = 0;
    std::int64_t waiting_crossing = 0;

    // Population Ledger
    std::int64_t init_animals = 0;
    std::int64_t recruited = 0;
    std::int64_t immigrated = 0;
    std::int64_t natural_mortality = 0;
    std::int64_t collision_mortality = 0;
    std::int64_t emigrated = 0;
    std::int64_t internal_in = 0;
    std::int64_t internal_out = 0;

    // Crossing Ledger
    std::int64_t init_waiting_crossing = 0;
    std::int64_t attempted_crossing = 0;
    std::int64_t safe_crossing = 0;
    std::int64_t failed_crossing = 0;
    std::int64_t turned_back_crossing = 0;

    std::int64_t population_ledger_residual() const;
    std::int64_t crossing_ledger_residual() const;
};

double capacity_multiplier(CapacityLevel cap);

double rule_priority(
    OperationRule rule,
    std::int64_t waiting_cross,
    double connectivity,
    double traffic_intensity,
    double cost_factor);

// Implements SIM-14 core mechanism MoveAlongMigrationRoutes.
void MoveAlongMigrationRoutes(
    Xoshiro256Pp& g,
    std::size_t tick,
    const Registry& reg,
    std::vector<EcoCorridorState>& states,
    MigrationRegime migr,
    DisruptionProfile disruption,
    PolicyId pol,
    double connectivity_ratio,
    OperationRule rule);

} // namespace transhumance
