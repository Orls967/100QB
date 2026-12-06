#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "movement.hpp"

namespace transhumance {

constexpr std::size_t TOTAL_SCENARIOS =
    NUM_DISRUPTIONS * NUM_MIGR_REGIMES * NUM_TRAFFIC_REGIMES *
    NUM_CAP_LEVELS * NUM_RULES * NUM_POLICIES; // 10*9*5*4*6*9 = 97,200

struct ScenarioSpec {
    std::size_t scenario_id = 0;
    DisruptionProfile disruption = DisruptionProfile::D0Nominal;
    MigrationRegime migr = MigrationRegime::Migr0Sedentary;
    TrafficRegime traffic = TrafficRegime::Traffic0LowStable;
    CapacityLevel cap = CapacityLevel::Cap0Tight;
    OperationRule rule = OperationRule::Rule0ConnectivityFirst;
    PolicyId pol = PolicyId::Pol0Control;
    std::size_t placebo_label = 0;
};

struct ScenarioResult {
    std::size_t scenario_id = 0;
    int disruption = 0;
    int migr = 0;
    int traffic = 0;
    int cap = 0;
    int rule = 0;
    int pol = 0;
    double migr_drive_mean = 0.0;
    std::int64_t safe_crossing_unit = 0;
    std::int64_t failed_crossing_unit = 0;
    std::int64_t turned_back_crossing_unit = 0;
    std::int64_t collision_death_unit = 0;
    std::int64_t traffic_delay_tick_unit = 0;
    std::int64_t traffic_diversion_unit = 0;
    double structure_util_ratio = 0.0;
    double habitat_connectivity_ratio = 0.0;
    double fragmentation_index = 0.0;
    std::int64_t population_ledger_residual = 0;
    std::int64_t crossing_ledger_residual = 0;
    std::int64_t habitat_ledger_residual = 0;
    std::size_t expected_pairs = 0;
    std::size_t observed_pairs = 0;
    std::size_t missing_pairs = 0;
    std::size_t self_pairs = 0;
    double pair_score_mean = 0.0;
    std::int64_t conservation_residual = 0;
};

ScenarioSpec decode_scenario(std::size_t idx);
std::vector<ScenarioSpec> build_all_scenarios();
std::vector<ScenarioSpec> build_small_scenarios();
std::vector<std::size_t> select_sample_indices();

std::string scenario_csv_header(bool include_scenario_col);
std::string scenario_csv_row(const ScenarioResult& r, bool include_scenario_col);

} // namespace transhumance
