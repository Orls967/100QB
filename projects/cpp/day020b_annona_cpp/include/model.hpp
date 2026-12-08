#pragma once

#include "pairs.hpp"
#include "registry.hpp"
#include "scenarios.hpp"
#include <string>
#include <vector>

namespace annona::model {

struct ScenarioResult {
    int scenario_id{0};
    scenarios::Disruption disruption{};
    scenarios::DemandRegime demand{};
    scenarios::HarvestRegime harvest{};
    scenarios::CapacityLevel capacity{};
    scenarios::DistributionRule rule{};
    scenarios::Policy policy{};

    int fulfilled_order_unit{0};
    int lapsed_order_unit{0};
    int distributed_stock_unit{0};
    int spoiled_stock_unit{0};
    double price_peak_unit{0.0};
    double order_wait_tick{0.0};
    double smallholder_wait_tick{0.0};
    double grain_wait_tick{0.0};
    double export_wait_tick{0.0};
    int no_show_idle_storage_unit{0};
    int offseason_idle_storage_unit{0};
    double supply_access_gap_ratio{0.0};
    double median_recovery_tick{0.0};
    double pair_interaction_score{0.0};

    int order_ledger_residual{0};
    int stock_ledger_residual{0};
    int storage_ledger_residual{0};
    int observed_pairs{0};
    int missing_pairs{0};
    int self_pairs{0};
};

struct TraceRecord {
    int scenario_id;
    int tick;
    const char* event;
    int fulfilled;
    int lapsed;
    int spoiled;
    int idle_storage;
};

ScenarioResult run_scenario(
    const registry::Registry& reg,
    pairs::WorkerScratch& ws,
    const scenarios::ScenarioSpec& sc,
    bool record_trace,
    std::vector<TraceRecord>* trace_out
) noexcept;

std::vector<ScenarioResult> run_parallel(
    const registry::Registry& reg,
    const std::vector<scenarios::ScenarioSpec>& specs,
    int workers
);

} // namespace annona::model
