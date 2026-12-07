#pragma once

#include "pairs.hpp"
#include "registry.hpp"
#include "scenarios.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace komorebi {

struct ScenarioResult {
    uint32_t scenario_id = 0;
    std::string code;
    const char* disruption = "";
    uint8_t demand_regime = 0;
    uint8_t grid_regime = 0;
    uint8_t cap_level = 0;
    const char* rule = "";
    uint8_t policy = 0;

    int64_t charged_vehicle_unit = 0;
    int64_t balked_vehicle_unit = 0;
    int64_t delivered_energy_unit = 0;
    int64_t curtailed_energy_unit = 0;
    double peak_load_unit = 0.0;
    double queue_wait_tick = 0.0;
    double flexible_wait_tick = 0.0;
    double highway_wait_tick = 0.0;
    double fleet_wait_tick = 0.0;
    double no_show_idle_charger_hour_unit = 0.0;
    double offpeak_idle_charger_hour_unit = 0.0;
    double charging_access_gap_ratio = 0.0;
    double median_recovery_tick = 0.0;

    int64_t vehicle_ledger_residual = 0;
    int64_t energy_ledger_residual = 0;
    int64_t charger_ledger_residual = 0;
    uint64_t observed_pairs = 0;
    uint64_t missing_pairs = 0;
    uint64_t self_pairs = 0;
    double pair_energy_sum = 0.0;
    uint64_t pair_hash = 0;
    std::array<uint64_t, 6> pair_routes{};
};

ScenarioResult RunScenarioCore(
    const ScenarioParams& params,
    PairScratch& scratch,
    bool use_seed_override,
    uint64_t seed_override,
    bool placebo_zero_label,
    bool run_full_pairs);

std::vector<ScenarioResult> RunScenariosParallel(
    const Registry& reg,
    const std::vector<uint32_t>& ids,
    size_t workers,
    bool run_full_pairs);

}  // namespace komorebi
