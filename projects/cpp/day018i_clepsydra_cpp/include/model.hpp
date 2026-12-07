#pragma once

#include "ecosystems.hpp"
#include "pairs.hpp"
#include "registry.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace clepsydra {

struct TraceEntry {
    std::size_t scenario_id;
    std::size_t tick;
    std::size_t eco_id;
    std::int64_t tank_water;
    std::int64_t battery_energy;
    std::int64_t brine_stock;
    const char* event_tag;
};

struct ScenarioRow {
    std::size_t scenario_id;
    std::size_t disruption;
    std::size_t demand_regime;
    std::size_t energy_regime;
    std::size_t cap_level;
    std::size_t rule;
    std::size_t policy;
    double delivered_water_unit;
    double unmet_demand_unit;
    double desalinated_water_unit;
    double recycled_water_unit;
    double consumed_energy_unit;
    double energy_cost_unit;
    double brine_discharge_unit;
    double treatment_energy_unit;
    double peak_demand_unit;
    double equity_gap_ratio;
    double storage_utilization_ratio;
    double median_recovery_tick;
    double pair_flux_index;
    std::int64_t water_residual;
    std::int64_t energy_residual;
    std::int64_t brine_residual;
    std::size_t observed_pairs;
    std::size_t missing_pairs;
    std::size_t self_pairs;
};

struct RunOutput {
    std::vector<ScenarioRow> rows;
    std::vector<TraceEntry> traces;
};

ScenarioRow run_scenario(
    std::size_t scenario_id,
    const Registry& reg,
    const std::vector<EcosystemBenchmark>& eco_profiles,
    WorkerScratch& scratch,
    std::vector<TraceEntry>* trace_out,
    bool placebo_zero_label);

RunOutput run_parallel(
    const std::vector<std::size_t>& scenario_ids,
    std::size_t workers,
    const Registry& reg,
    const std::vector<EcosystemBenchmark>& eco_profiles,
    bool collect_sentinel_traces);

} // namespace clepsydra
