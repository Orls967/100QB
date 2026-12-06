#pragma once

#include "pairs.hpp"
#include "registry.hpp"
#include "scenarios.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace taxis {

constexpr int kNumTicks = 630;

struct TraceRow {
    uint32_t scenario_id = 0;
    int tick = 0;
    int64_t carried_load = 0;
    int64_t abandoned_load = 0;
    int64_t serviceable_ts = 0;
    int64_t primary_delay = 0;
    int64_t propagated_delay = 0;
    double on_time_ratio = 0.0;
    double conn_success_ratio = 0.0;
    int64_t crew_overtime = 0;
};

struct ScenarioResult {
    ScenarioSpec spec{};
    int64_t expected_pairs = kDirectedPairs;
    int64_t observed_pairs = 0;
    int64_t missing_pairs = 0;
    int64_t self_pairs = 0;
    double pair_score_sum = 0.0;

    int64_t carried_load_unit = 0;
    int64_t healthy_side_carried_unit = 0;
    int64_t abandoned_load_unit = 0;
    int64_t stranded_load_unit = 0;
    int64_t primary_delay_tick_unit = 0;
    int64_t propagated_delay_tick_unit = 0;
    double on_time_ratio = 0.0;
    double connection_success_ratio = 0.0;
    int64_t serviceable_trainset_unit = 0;
    double trainset_utilization_ratio = 0.0;
    int64_t crew_overtime_unit = 0;
    double track_slot_utilization_ratio = 0.0;
    double median_recovery_tick = 0.0;
    int64_t policy_cost_unit = 0;

    int64_t load_ledger_residual = 0;
    int64_t trainset_ledger_residual = 0;
    int64_t delay_ledger_residual = 0;

    std::vector<TraceRow> trace_rows;
};

struct EcoBenchmarkResult {
    int eco_id = 0;
    std::string name;
    double benchmark_val = 0.0;
    double fixture_val = 0.0;
    bool fixture_pass = false;
    double observed_ratio = 0.0;
};

void capacity_class(uint8_t cap_level, int64_t& slot_cap, int64_t& trainsets, int64_t& spare_pool, int64_t& relief_pool);

ScenarioResult run_scenario(
    const Registry& reg,
    const ScenarioSpec& sp,
    PairWorkspace& ws,
    const PolicyConfig* pol_override = nullptr,
    bool record_trace = false,
    bool skip_pairs = false
);

std::vector<ScenarioResult> run_grid(const Registry& reg, const std::vector<ScenarioSpec>& grid, int workers, bool full_trace);

std::array<EcoBenchmarkResult, kNumEcosystems> run_ecosystem_benchmarks(const Registry& reg);

std::string format_csv_header();
std::string format_csv_row(const ScenarioResult& r);

} // namespace taxis
