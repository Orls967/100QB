#pragma once
#include "pairs.hpp"
#include "registry.hpp"
#include <cstddef>
#include <cstdint>
#include <vector>

namespace agora {

struct TraceEntry {
    std::size_t scenario_id;
    std::size_t tick;
    std::size_t cluster_id;
    int64_t vacant_slots;
    int64_t browsing_customers;
    int64_t valid_permits;
    const char* event_tag;
};

struct ScenarioRow {
    std::size_t scenario_id;
    std::size_t disruption;
    std::size_t foot_regime;
    std::size_t permit_regime;
    std::size_t cap_level;
    std::size_t rule;
    std::size_t policy;
    double purchasing_customer_unit;
    double departed_customer_unit;
    double allocated_stall_slot_unit;
    double vacant_slot_tick;
    double permit_compliance_ratio;
    double vendor_exit_unit;
    double fee_revenue_unit;
    double small_vendor_exclusion_ratio;
    double slot_utilization_ratio;
    double setup_disruption_unit;
    double revenue_equity_gap_ratio;
    double median_recovery_tick;
    double pair_flux_index;
    int64_t slot_residual;
    int64_t customer_residual;
    int64_t permit_residual;
    std::size_t observed_pairs;
    std::size_t missing_pairs;
    std::size_t self_pairs;
};

void RunScenario(
    std::size_t scenario_id,
    const Registry& reg,
    WorkerScratch& scratch,
    bool collect_trace,
    bool placebo_zero_label,
    ScenarioRow& out_row,
    std::vector<TraceEntry>& out_traces
);

void RunParallel(
    const std::vector<std::size_t>& scenario_ids,
    std::size_t workers,
    const Registry& reg,
    bool collect_sentinel_traces,
    std::vector<ScenarioRow>& out_rows,
    std::vector<TraceEntry>& out_traces
);

} // namespace agora
