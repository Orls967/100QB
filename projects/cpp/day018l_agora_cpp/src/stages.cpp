#include "stages.hpp"
#include "audit.hpp"
#include "catalogs.hpp"
#include "scenarios.hpp"
#include <chrono>
#include <cmath>

namespace agora {

SimulationPipelineResult ExecuteAgoraPipeline(bool small_mode, std::size_t workers) {
    SimulationPipelineResult res{};
    res.stages.reserve(kNumStages);

    const auto t0 = std::chrono::steady_clock::now();
    res.registry = Registry::Build();
    const auto t1 = std::chrono::steady_clock::now();
    res.stages.push_back(StageTiming{
        0,
        "build_market_registry",
        std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count(),
    });

    res.distinct_ecosystems = res.registry.CountDistinctEcosystems();
    const auto [unused, min_c] = CheckRegistry(res.registry);
    res.unused_roles = unused;
    res.min_entities_per_role = min_c;
    res.catalog_ok = VerifyAgoraCatalogs();
    res.hand_ok = VerifyHandFixtures(res.registry);
    res.stages.push_back(StageTiming{1, "audit_ecosystems_and_fixtures", 0});

    // Placebo negative control: POL_1 scenario with zero-label override must equal POL_0 bit-for-bit
    WorkerScratch scratch;
    ScenarioRow ctrl_row{};
    ScenarioRow plac_row{};
    std::vector<TraceEntry> dummy_tr;
    RunScenario(0, res.registry, scratch, false, false, ctrl_row, dummy_tr);
    RunScenario(1, res.registry, scratch, false, true, plac_row, dummy_tr);
    res.placebo_diff = std::abs(ctrl_row.purchasing_customer_unit - plac_row.purchasing_customer_unit)
        + std::abs(ctrl_row.fee_revenue_unit - plac_row.fee_revenue_unit);

    std::vector<std::size_t> scenario_ids;
    if (small_mode) {
        scenario_ids = BuildSmallGrid();
    } else {
        scenario_ids.resize(kTotalScenarios);
        for (std::size_t i = 0; i < kTotalScenarios; ++i) {
            scenario_ids[i] = i;
        }
    }

    const auto t2 = std::chrono::steady_clock::now();
    RunParallel(scenario_ids, workers, res.registry, true, res.rows, res.traces);
    const auto t3 = std::chrono::steady_clock::now();
    res.stages.push_back(StageTiming{
        2,
        "parallel_scenario_execution",
        std::chrono::duration_cast<std::chrono::microseconds>(t3 - t2).count(),
    });

    res.trace_ok = VerifyReferenceTrace(res.traces);

    for (std::size_t sid = res.stages.size(); sid < kNumStages; ++sid) {
        res.stages.push_back(StageTiming{sid, "agora_stage_checkpoint", 0});
    }

    return res;
}

} // namespace agora
