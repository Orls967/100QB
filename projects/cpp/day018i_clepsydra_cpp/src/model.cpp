#include "model.hpp"
#include "brine.hpp"
#include "demand.hpp"
#include "desal.hpp"
#include "energy.hpp"
#include "rng.hpp"
#include "scenarios.hpp"

#include <algorithm>
#include <array>
#include <thread>

namespace clepsydra {

ScenarioRow run_scenario(
    std::size_t scenario_id,
    const Registry& reg,
    const std::vector<EcosystemBenchmark>& eco_profiles,
    WorkerScratch& scratch,
    std::vector<TraceEntry>* trace_out,
    bool placebo_zero_label) {

    ScenarioParams sc = decode_scenario(scenario_id);
    if (placebo_zero_label) sc.policy = 0;
    const CapacitySpec cap = capacity_spec(sc.cap_level);
    Xoshiro256Pp rng(crn_seed(sc.crn_base_id));

    const std::int64_t init_tank_2 = cap.tank_cap / 2;
    const std::int64_t init_tank_3 = (sc.policy == 7) ? (cap.desal_cap * 12) : 0;
    const std::int64_t init_water_total = init_tank_2 + init_tank_3;
    const std::int64_t init_energy_batt = cap.battery_cap / 2;
    const std::int64_t init_brine = 40;

    scratch.fed_state.reset(0, 0, 0);
    scratch.fed_state.tank_water[2] = init_tank_2;
    scratch.fed_state.tank_water[3] = init_tank_3;
    scratch.fed_state.battery_energy[10] = init_energy_batt;
    scratch.fed_state.brine_stock[11] = init_brine;

    std::int64_t desal_tot = 0, recyc_tot = 0, deliv_tot = 0, leak_tot = 0, unmet_tot = 0;
    std::int64_t renew_tot = 0, grid_tot = 0, cons_e_tot = 0, curt_e_tot = 0, treat_e_tot = 0;
    std::int64_t prod_b_tot = 0, disch_b_tot = 0, proc_b_tot = 0;
    double e_cost_sum = 0.0, peak_dem_max = 0.0, eq_gap_sum = 0.0, stor_util_sum = 0.0;

    for (std::size_t tick = 0; tick < NUM_TIME_STEPS; ++tick) {
        std::array<double, NUM_CLUSTERS> c_dem{};
        std::array<double, NUM_CLUSTERS> c_en{};
        for (std::size_t c = 0; c < NUM_CLUSTERS; ++c) {
            c_dem[c] = rng.lognormal(0.0, 0.20);
            c_en[c] = rng.lognormal(0.0, 0.18);
        }

        const DesalStepOut des = ProduceAndStoreWater(tick, sc, reg, eco_profiles, rng, scratch.fed_state);
        const BrineStepOut br = ScheduleBrineStep(tick, sc, scratch.fed_state);
        const EnergyStepOut en = ScheduleEnergyStep(tick, sc, reg, c_en, des, br.process_energy_req, rng, scratch.fed_state);
        const DemandStepOut dem = AllocateSeasonalDemand(tick, sc, reg, eco_profiles, c_dem, rng, scratch.fed_state);

        desal_tot += des.desalinated_water;
        recyc_tot += des.recycled_water;
        treat_e_tot += des.treatment_energy_req;
        prod_b_tot += des.produced_brine;

        disch_b_tot += br.discharged_brine;
        proc_b_tot += br.processed_brine;

        renew_tot += en.renewable_energy;
        grid_tot += en.grid_energy;
        cons_e_tot += en.consumed_energy;
        curt_e_tot += en.curtailed_energy;
        e_cost_sum += en.energy_cost + dem.tanker_cost;

        deliv_tot += dem.delivered_water;
        leak_tot += dem.leakage_water;
        unmet_tot += dem.unmet_demand;
        if (dem.peak_demand > peak_dem_max) peak_dem_max = dem.peak_demand;
        eq_gap_sum += dem.equity_gap;
        stor_util_sum += dem.storage_util_ratio;

        if (trace_out != nullptr) {
            const char* tag = (dem.unmet_demand > 0) ? "unmet_demand" : (des.recycled_water > 0 ? "water_prod_reuse" : "energy_brine");
            trace_out->push_back(TraceEntry{
                scenario_id, tick, tick % NUM_ECOSYSTEMS,
                scratch.fed_state.tank_water[2],
                scratch.fed_state.battery_energy[10],
                scratch.fed_state.brine_stock[11],
                tag
            });
        }
    }

    std::int64_t final_water = 0;
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) final_water += scratch.fed_state.tank_water[e];
    const std::int64_t final_energy = scratch.fed_state.battery_energy[10];
    const std::int64_t final_brine = scratch.fed_state.brine_stock[11];

    const std::int64_t w_res = (init_water_total + desal_tot + recyc_tot) - (deliv_tot + leak_tot + final_water);
    const std::int64_t e_res = (init_energy_batt + renew_tot + grid_tot) - (cons_e_tot + curt_e_tot + final_energy);
    const std::int64_t b_res = (init_brine + prod_b_tot) - (disch_b_tot + proc_b_tot + final_brine);

    const AllPairsResult pr = EvaluateAllPairs(reg.soa, reg, scenario_id, scratch, false);
    const double mean_rec = scratch.fed_state.recovery_events > 0
        ? static_cast<double>(scratch.fed_state.recovery_sum_ticks) / static_cast<double>(scratch.fed_state.recovery_events)
        : 0.0;

    return ScenarioRow{
        scenario_id, sc.disruption, sc.demand_regime, sc.energy_regime, sc.cap_level, sc.rule,
        decode_scenario(scenario_id).policy,
        static_cast<double>(deliv_tot),
        static_cast<double>(unmet_tot),
        static_cast<double>(desal_tot),
        static_cast<double>(recyc_tot),
        static_cast<double>(cons_e_tot),
        e_cost_sum,
        static_cast<double>(disch_b_tot),
        static_cast<double>(treat_e_tot),
        peak_dem_max,
        eq_gap_sum / static_cast<double>(NUM_TIME_STEPS),
        stor_util_sum / static_cast<double>(NUM_TIME_STEPS),
        mean_rec,
        pr.total_flux_index,
        w_res, e_res, b_res,
        pr.observed_pairs, pr.missing_pairs, pr.self_pairs
    };
}

RunOutput run_parallel(
    const std::vector<std::size_t>& scenario_ids,
    std::size_t workers,
    const Registry& reg,
    const std::vector<EcosystemBenchmark>& eco_profiles,
    bool collect_sentinel_traces) {

    const std::size_t n = scenario_ids.size();
    const std::size_t w = std::max<std::size_t>(1, std::min(workers, std::max<std::size_t>(1, n)));
    const std::size_t chunk = (n + w - 1) / w;

    std::vector<RunOutput> chunks(w);
    std::vector<std::thread> threads;
    threads.reserve(w);

    for (std::size_t wi = 0; wi < w; ++wi) {
        threads.emplace_back([&, wi]() {
            const std::size_t start = wi * chunk;
            const std::size_t end = std::min(n, (wi + 1) * chunk);
            if (start >= end) return;
            WorkerScratch scratch;
            chunks[wi].rows.reserve(end - start);
            for (std::size_t idx = start; idx < end; ++idx) {
                const std::size_t sid = scenario_ids[idx];
                const bool want_tr = collect_sentinel_traces && decode_scenario(sid).is_sentinel;
                chunks[wi].rows.push_back(run_scenario(
                    sid, reg, eco_profiles, scratch,
                    want_tr ? &chunks[wi].traces : nullptr,
                    false));
            }
        });
    }
    for (auto& t : threads) t.join();

    RunOutput merged;
    merged.rows.reserve(n);
    for (auto& c : chunks) {
        merged.rows.insert(merged.rows.end(), c.rows.begin(), c.rows.end());
        merged.traces.insert(merged.traces.end(), c.traces.begin(), c.traces.end());
    }
    return merged;
}

} // namespace clepsydra
