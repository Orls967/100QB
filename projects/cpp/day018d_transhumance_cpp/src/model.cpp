#include "model.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <thread>

#include "crossing.hpp"
#include "habitat.hpp"
#include "mortality.hpp"
#include "movement.hpp"
#include "rng.hpp"

namespace transhumance {

ScenarioResult run_scenario(
    const Registry& reg,
    WorkerScratch& ws,
    const ScenarioSpec& spec,
    std::vector<TraceRecord>* trace_out) {
    const std::uint64_t seed = splitmix64_hash(
        0x5452414E5348554DULL ^
        (static_cast<std::uint64_t>(spec.scenario_id) * 0x9E3779B97F4A7C15ULL));
    Xoshiro256Pp rng(seed);

    const double cap_mult = capacity_multiplier(spec.cap);
    std::vector<EcoCorridorState> states(NUM_ECOSYSTEMS);
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        EcoCorridorState& st = states[e];
        st.eco_id = e;
        st.cluster_id = reg.ecosystems[e].cluster_id;
        const std::int64_t base_animals =
            140 + static_cast<std::int64_t>((e % 5) * 18);
        st.init_animals = static_cast<std::int64_t>(
            std::llround(static_cast<double>(base_animals) * cap_mult));
        st.animals = st.init_animals;
        const std::int64_t base_cap = 22 + static_cast<std::int64_t>((e % 4) * 6);
        st.crossing_cap = std::max<std::int64_t>(
            4, static_cast<std::int64_t>(
                   std::llround(static_cast<double>(base_cap) * cap_mult)));
        st.waiting_crossing = 0;
        st.init_waiting_crossing = 0;
    }

    HabitatState hab = init_habitat_state(spec.cap);
    CrossingStats cstats;

    char sc_name[32];
    if (trace_out != nullptr) {
        std::snprintf(sc_name, sizeof(sc_name), "sc_%05zu", spec.scenario_id);
    }

    for (std::size_t tick = 0; tick < NUM_TIME_STEPS; ++tick) {
        FragmentAndRestoreHabitat(tick, hab, spec.disruption, spec.pol);
        MoveAlongMigrationRoutes(
            rng, tick, reg, states, spec.migr, spec.disruption, spec.pol,
            hab.connectivity_ratio, spec.rule);
        ResolveRoadCrossings(
            rng, tick, states, spec.traffic, spec.cap, spec.disruption,
            spec.pol, cstats);
        step_population_dynamics(rng, tick, states);

        if (trace_out != nullptr && (tick % 126 == 0 || tick + 1 == NUM_TIME_STEPS)) {
            std::string ev = "tick_step";
            if (tick == 0) {
                ev = "init_corridor";
            } else if (tick + 1 == NUM_TIME_STEPS) {
                ev = "end_corridor";
            } else if (tick == 252) {
                ev = "migration_peak";
            } else if (tick == 504) {
                ev = "habitat_recovery";
            }
            trace_out->push_back(TraceRecord{sc_name, tick, ev});
        }
    }

    const PairSummary ps = EvaluateAllPairs(reg, ws, spec.scenario_id);

    double migr_drive_sum = 0.0;
    for (double v : ws.migr_drive) {
        migr_drive_sum += v;
    }

    ScenarioResult res;
    res.scenario_id = spec.scenario_id;
    res.disruption = static_cast<int>(spec.disruption);
    res.migr = static_cast<int>(spec.migr);
    res.traffic = static_cast<int>(spec.traffic);
    res.cap = static_cast<int>(spec.cap);
    res.rule = static_cast<int>(spec.rule);
    res.pol = static_cast<int>(spec.pol);
    res.migr_drive_mean =
        ws.migr_drive.empty() ? 0.0
                              : migr_drive_sum / static_cast<double>(ws.migr_drive.size());

    std::int64_t pop_res = 0;
    std::int64_t cross_res = 0;
    for (const auto& st : states) {
        res.safe_crossing_unit += st.safe_crossing;
        res.failed_crossing_unit += st.failed_crossing;
        res.turned_back_crossing_unit += st.turned_back_crossing;
        res.collision_death_unit += st.collision_mortality;
        pop_res += st.population_ledger_residual();
        cross_res += st.crossing_ledger_residual();
    }

    res.traffic_delay_tick_unit = cstats.traffic_delay_ticks;
    res.traffic_diversion_unit = cstats.traffic_diversion_units;
    res.structure_util_ratio =
        cstats.structure_samples > 0
            ? cstats.structure_util_accum /
                  static_cast<double>(cstats.structure_samples)
            : 0.0;
    res.habitat_connectivity_ratio = hab.connectivity_ratio;
    res.fragmentation_index = hab.fragmentation_index;
    res.population_ledger_residual = pop_res;
    res.crossing_ledger_residual = cross_res;
    res.habitat_ledger_residual = hab.habitat_ledger_residual();
    res.expected_pairs = ps.expected_pairs;
    res.observed_pairs = ps.observed_pairs;
    res.missing_pairs = ps.missing_pairs;
    res.self_pairs = ps.self_pairs;
    res.pair_score_mean =
        ps.observed_pairs > 0
            ? ps.score_sum / static_cast<double>(ps.observed_pairs)
            : 0.0;
    res.conservation_residual =
        std::abs(res.population_ledger_residual) +
        std::abs(res.crossing_ledger_residual) +
        std::abs(res.habitat_ledger_residual);

    return res;
}

std::vector<ScenarioResult> run_parallel(
    const Registry& reg,
    const std::vector<ScenarioSpec>& specs,
    std::size_t num_workers,
    std::vector<TraceRecord>* trace_out) {
    if (specs.empty()) {
        return {};
    }
    const std::size_t n = specs.size();
    const std::size_t workers =
        std::max<std::size_t>(1, std::min(num_workers, n));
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
            std::vector<TraceRecord>* tr =
                trace_out != nullptr ? &local_traces[w] : nullptr;
            for (std::size_t i = begin; i < end; ++i) {
                results[i] = run_scenario(reg, ws, specs[i], tr);
            }
        });
    }

    for (auto& th : threads) {
        th.join();
    }

    if (trace_out != nullptr) {
        for (const auto& lt : local_traces) {
            trace_out->insert(trace_out->end(), lt.begin(), lt.end());
        }
    }
    return results;
}

} // namespace transhumance
