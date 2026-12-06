#include "model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <thread>

#include "apprenticeship.hpp"
#include "decay.hpp"
#include "materials.hpp"
#include "rng.hpp"
#include "sequencing.hpp"

namespace zunft {

ScenarioResult run_scenario(
    const Registry& reg,
    WorkerScratch& ws,
    const ScenarioSpec& spec,
    std::vector<TraceRecord>* trace_out) {
    const std::uint64_t seed = splitmix64_hash(
        0x5A554E4654533233ULL ^
        (static_cast<std::uint64_t>(spec.scenario_id) * 0x9E3779B97F4A7C15ULL));
    Xoshiro256Pp rng(seed);

    const double cap_mult = capacity_multiplier(spec.cap);
    std::vector<WorkshopState> states(NUM_ECOSYSTEMS);
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        WorkshopState& st = states[e];
        st.eco_id = e;
        st.cluster_id = reg.ecosystems[e].cluster_id;
        st.initial_material_unit = static_cast<std::int64_t>(
            std::llround((36.0 + static_cast<double>(e % 5) * 6.0) * cap_mult));
        st.material_stock = st.initial_material_unit;
        st.initial_skill_hour_unit = static_cast<std::int64_t>(
            std::llround((28.0 + static_cast<double>(e % 4) * 5.0) * cap_mult));
        st.skill_hours = st.initial_skill_hour_unit;
        st.initial_backlog_work_unit = static_cast<std::int64_t>(
            24 + static_cast<std::int64_t>((e % 6) * 4));
        st.backlog_work = st.initial_backlog_work_unit;
        st.budget_pool = 100.0 * cap_mult;
    }

    char sc_name[32];
    if (trace_out != nullptr) {
        std::snprintf(sc_name, sizeof(sc_name), "sc_%05zu", spec.scenario_id);
    }

    for (std::size_t tick = 0; tick < NUM_TIME_STEPS; ++tick) {
        ProcureAndConsumeMaterials(
            rng, tick, reg, states, spec.scarc, spec.cap, spec.disruption, spec.pol);
        TransferMasterSkill(
            rng, tick, states, spec.skill_reg, spec.cap, spec.disruption, spec.pol);
        SequenceRestorationQueue(
            rng, tick, states, spec.rule, spec.cap, spec.disruption, spec.pol);
        step_heritage_decay(
            rng, tick, states, spec.disruption, spec.pol);

        if (trace_out != nullptr && (tick % 126 == 0 || tick + 1 == NUM_TIME_STEPS)) {
            std::string ev = "season_tick";
            if (tick == 0) ev = "init_guild";
            else if (tick + 1 == NUM_TIME_STEPS) ev = "end_guild";
            else if (tick == 252) ev = "season2_peak";
            else if (tick == 504) ev = "season3_recovery";
            trace_out->push_back(TraceRecord{sc_name, tick, ev});
        }
    }

    const PairSummary ps = EvaluateAllPairs(reg, ws, spec.scenario_id);

    ScenarioResult res;
    res.scenario_id = spec.scenario_id;
    res.disruption = static_cast<int>(spec.disruption);
    res.scarc = static_cast<int>(spec.scarc);
    res.skill_reg = static_cast<int>(spec.skill_reg);
    res.cap = static_cast<int>(spec.cap);
    res.rule = static_cast<int>(spec.rule);
    res.pol = static_cast<int>(spec.pol);

    std::array<double, NUM_ECOSYSTEMS> eco_wait{};
    std::array<double, NUM_ECOSYSTEMS> eco_rec{};
    std::int64_t total_backlog_in = 0;

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const auto& st = states[e];
        res.completed_work_unit += st.completed_work_unit;
        res.deferred_loss_work_unit += st.deferred_loss_work_unit;
        res.consumed_material_unit += st.consumed_material_unit;
        res.wasted_material_unit += st.wasted_material_unit;
        res.procured_material_unit += st.procured_material_unit;
        res.applied_skill_hour_unit += st.applied_skill_hour_unit;
        res.final_skill_hour_unit += st.skill_hours;
        res.authenticity_loss_unit += st.authenticity_loss_unit;
        res.travel_hour_unit += st.travel_hour_unit;
        res.material_ledger_residual += st.material_ledger_residual();
        res.skill_ledger_residual += st.skill_ledger_residual();
        res.workload_ledger_residual += st.workload_ledger_residual();

        total_backlog_in += st.initial_backlog_work_unit + st.newly_damaged_work_unit;
        eco_wait[e] = st.wait_samples > 0
                          ? st.wait_tick_accum / static_cast<double>(st.wait_samples)
                          : 0.0;
        eco_rec[e] = st.recovery_samples > 0
                         ? st.recovery_tick_accum / static_cast<double>(st.recovery_samples)
                         : 0.0;
    }

    std::sort(eco_wait.begin(), eco_wait.end());
    std::sort(eco_rec.begin(), eco_rec.end());
    res.median_wait_tick = 0.5 * (eco_wait[14] + eco_wait[15]);
    res.median_recovery_tick = 0.5 * (eco_rec[14] + eco_rec[15]);
    res.backlog_clearance_ratio =
        total_backlog_in > 0
            ? static_cast<double>(res.completed_work_unit) / static_cast<double>(total_backlog_in)
            : 0.0;

    res.expected_pairs = ps.expected_pairs;
    res.observed_pairs = ps.observed_pairs;
    res.missing_pairs = ps.missing_pairs;
    res.self_pairs = ps.self_pairs;
    res.pair_score_mean =
        ps.observed_pairs > 0
            ? ps.score_sum / static_cast<double>(ps.observed_pairs)
            : 0.0;
    res.conservation_residual =
        std::abs(res.material_ledger_residual) +
        std::abs(res.skill_ledger_residual) +
        std::abs(res.workload_ledger_residual);
    return res;
}

std::vector<ScenarioResult> run_parallel(
    const Registry& reg,
    const std::vector<ScenarioSpec>& specs,
    std::size_t num_workers,
    std::vector<TraceRecord>* trace_out) {
    if (specs.empty()) return {};
    const std::size_t n = specs.size();
    const std::size_t workers = std::max<std::size_t>(1, std::min(num_workers, n));
    std::vector<ScenarioResult> results(n);

    if (workers == 1) {
        WorkerScratch ws = WorkerScratch::create(reg);
        for (std::size_t i = 0; i < n; ++i) {
            results[i] = run_scenario(reg, ws, specs[i], trace_out);
        }
        return results;
    }

    std::vector<std::vector<TraceRecord>> local_traces(workers);
    std::vector<std::thread> threads;
    threads.reserve(workers);
    for (std::size_t w = 0; w < workers; ++w) {
        const std::size_t begin = (n * w) / workers;
        const std::size_t end = (n * (w + 1)) / workers;
        threads.emplace_back([&, w, begin, end]() {
            WorkerScratch ws = WorkerScratch::create(reg);
            std::vector<TraceRecord>* tr = trace_out != nullptr ? &local_traces[w] : nullptr;
            for (std::size_t i = begin; i < end; ++i) {
                results[i] = run_scenario(reg, ws, specs[i], tr);
            }
        });
    }
    for (auto& th : threads) th.join();
    if (trace_out != nullptr) {
        for (const auto& lt : local_traces) {
            trace_out->insert(trace_out->end(), lt.begin(), lt.end());
        }
    }
    return results;
}

} // namespace zunft
