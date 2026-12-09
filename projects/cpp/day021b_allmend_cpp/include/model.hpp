#pragma once
#include "pairs.hpp"
#include "registry.hpp"
#include "scenarios.hpp"
#include <cstdint>
#include <vector>

namespace allmend {

struct TraceRecord {
    int scenario_id;
    int tick;
    int src_ent;
    int dst_ent;
    uint8_t route_kind;
    int64_t grazed_forage;
    int64_t trampled_forage;
    int64_t admitted_herds;
    int64_t trespass_herds;
};

struct ScenarioResult {
    ScenarioSpec spec{};

    // Forage biomass ledger (exact integer conservation)
    int64_t init_forage_unit{};
    int64_t regrown_forage_unit{};
    int64_t grazed_forage_unit{};
    int64_t trampled_lost_forage_unit{};
    int64_t final_forage_unit{};

    // Herd-day ledger (exact integer conservation)
    int64_t init_pending_herd_unit{};
    int64_t scheduled_herd_unit{};
    int64_t admitted_herd_unit{};
    int64_t trespass_herd_unit{};
    int64_t final_pending_herd_unit{};

    // Patrol slot ledger (exact integer conservation)
    int64_t init_free_slot_unit{};
    int64_t opened_slot_unit{};
    int64_t used_slot_unit{};
    int64_t idle_lost_slot_unit{};
    int64_t final_free_slot_unit{};

    // Domain metrics
    double forage_depletion_peak_ratio{};
    double grazing_wait_tick{};
    double small_flock_wait_tick{};
    double trespass_wait_tick{};
    int64_t no_show_idle_slot_unit{};
    int64_t winter_idle_slot_unit{};
    double water_stress_ratio{};
    double commons_access_gap_ratio{};
    double median_recovery_tick{};
    double pair_coupling_score{};

    // All-pairs bitmap audit
    int64_t expected_pairs{};
    int64_t observed_pairs{};
    int64_t missing_pairs{};
    int64_t self_pairs{};

    bool forage_ledger_ok{};
    bool herd_ledger_ok{};
    bool slot_ledger_ok{};
};

ScenarioResult run_scenario(
    const Registry& reg,
    WorkerScratch& ws,
    const ScenarioSpec& sc,
    bool record_trace = false,
    std::vector<TraceRecord>* traces = nullptr
);

std::vector<ScenarioResult> run_parallel(
    const Registry& reg,
    const std::vector<ScenarioSpec>& specs,
    int workers
);

} // namespace allmend
