#include "model.hpp"
#include "forage.hpp"
#include "pasture.hpp"
#include "patrol.hpp"
#include "rng.hpp"
#include "rotation.hpp"
#include <algorithm>
#include <cmath>
#include <thread>

namespace allmend {

ScenarioResult run_scenario(
    const Registry& reg,
    WorkerScratch& ws,
    const ScenarioSpec& sc,
    bool record_trace,
    std::vector<TraceRecord>* traces
) {
    Xoshiro256pp prng(sc.base_seed);
    bool placebo = sc.is_placebo;
    uint8_t pol = sc.policy;

    auto cp = capacity_profile(sc.capacity, pol, placebo);
    int64_t init_forage = cp.init_forage_unit;
    int64_t forage_stock = init_forage;

    PastureState ps{};
    for (int c = 0; c < NUM_CLUSTERS; ++c) {
        double b = prng.beta(3.4, 2.6);
        ps.cluster_biomass[c] = (static_cast<double>(forage_stock) / NUM_CLUSTERS) * (0.85 + 0.30 * b);
    }

    RotationQueueState rq{28, 22, 0, 0};
    int64_t init_pending = rq.small_pending + rq.large_pending;

    int64_t init_free_slots = cp.base_patrol_slot / 2;
    int64_t free_slots = init_free_slots;

    int64_t regrown_tot = 0, grazed_tot = 0, trampled_tot = 0;
    int64_t sched_tot = 0, admitted_tot = 0, trespass_tot = 0;
    int64_t opened_tot = 0, used_tot = 0, idle_tot = 0, no_show_tot = 0, winter_idle_tot = 0;
    int64_t tres_wait_accum = 0;
    double depl_peak = 0.0, water_stress_sum = 0.0, gap_sum = 0.0;

    int64_t rec_ticks[32]{};
    int rec_cnt = 0;

    int weibull_tick = static_cast<int>(std::llround(prng.weibull(2.1, 175.0)));

    for (int t = 0; t < NUM_TICKS; ++t) {
        double noise_u = prng.next_double();
        double weather_shock = prng.normal();
        int poisson_arr = prng.poisson(32.0 + static_cast<double>(sc.graz_regime) * 3.2);
        double gamma_rot = prng.gamma(3.0, 0.34);
        int fence_shock = prng.poisson(0.2);

        if (t == weibull_tick && sc.disruption == 0) {
            poisson_arr += 3;
        }
        if (sc.graz_regime == 5 && noise_u > 0.78) {
            poisson_arr += 6;
        }
        if (sc.graz_regime == 6 && (t % 7 >= 5)) {
            poisson_arr += 3;
        }
        (void)fence_shock;

        int cyc = t % CYCLE_TICKS;
        bool is_summer = cyc < SUMMER_TICKS;
        if (sc.disruption == 4 && t >= 95 && t < 120) is_summer = false;

        // 1. EnforceBordersAndPatrol (slot opening & baseline maintenance)
        auto pat_pre = EnforceBordersAndPatrol({
            t, sc.disruption, sc.capacity, pol, placebo, is_summer, free_slots, 0
        }, ps);

        int64_t avail_for_rot = free_slots + pat_pre.opened_slots - pat_pre.no_show_idle_lost - pat_pre.winter_idle_lost;
        if (avail_for_rot < 0) avail_for_rot = 0;

        // 2. RotateHerdsAndWater
        auto r_out = RotateHerdsAndWater({
            t, sc.disruption, sc.graz_regime, sc.capacity, sc.rule, pol, placebo,
            poisson_arr, gamma_rot, is_summer, avail_for_rot
        }, rq, ps);

        // 3. EnforceBordersAndPatrol with observed trespass
        auto pat_out = EnforceBordersAndPatrol({
            t, sc.disruption, sc.capacity, pol, placebo, is_summer, free_slots, r_out.trespass_herds
        }, ps);

        // 4. GrowAndGrazePasture
        auto p_out = GrowAndGrazePasture({
            t, sc.disruption, sc.graz_regime, sc.grow_regime, sc.capacity, pol, placebo,
            forage_stock, cp.max_forage_cap, r_out.admitted_herds, r_out.trespass_herds,
            weather_shock, noise_u
        }, ps);

        forage_stock = p_out.new_forage_stock;
        regrown_tot += p_out.regrown_forage;
        grazed_tot += p_out.grazed_forage;
        trampled_tot += p_out.trampled_lost_forage;
        if (p_out.depletion_ratio > depl_peak) depl_peak = p_out.depletion_ratio;

        sched_tot += r_out.scheduled_herds;
        admitted_tot += r_out.admitted_herds;
        trespass_tot += r_out.trespass_herds;
        water_stress_sum += r_out.water_stress_ratio;
        gap_sum += r_out.access_gap_ratio;

        int64_t tick_used = std::min(free_slots + pat_out.opened_slots - pat_out.no_show_idle_lost - pat_out.winter_idle_lost,
                                     pat_out.patrol_used);
        if (tick_used < 0) tick_used = 0;
        int64_t tick_idle = pat_out.no_show_idle_lost + pat_out.winter_idle_lost;
        int64_t new_free = free_slots + pat_out.opened_slots - tick_used - tick_idle;
        if (new_free > cp.base_patrol_slot) {
            int64_t ex = new_free - cp.base_patrol_slot;
            tick_idle += ex;
            if (!is_summer) pat_out.winter_idle_lost += ex;
            new_free = cp.base_patrol_slot;
        }
        free_slots = new_free;

        opened_tot += pat_out.opened_slots;
        used_tot += tick_used;
        idle_tot += tick_idle;
        no_show_tot += pat_out.no_show_idle_lost;
        winter_idle_tot += pat_out.winter_idle_lost;
        tres_wait_accum += pat_out.trespass_wait_inc;

        if (pat_out.recovery_score > 0 && rec_cnt < 32) {
            rec_ticks[rec_cnt++] = pat_out.recovery_score;
        }

        if (record_trace && traces != nullptr && (t % 20 == 0 || t == NUM_TICKS - 1)) {
            int src = (t * 17) % NUM_ENTITIES;
            int dst = (src + 35) % NUM_ENTITIES;
            traces->push_back({
                sc.id, t, src, dst,
                reg.route_matrix[static_cast<size_t>(src) * NUM_ENTITIES + static_cast<size_t>(dst)],
                p_out.grazed_forage, p_out.trampled_lost_forage,
                r_out.admitted_herds, r_out.trespass_herds
            });
        }
    }

    double med_rec = 0.0;
    if (rec_cnt > 0) {
        std::sort(rec_ticks, rec_ticks + rec_cnt);
        med_rec = static_cast<double>(rec_ticks[rec_cnt / 2]);
    }

    auto pa = EvaluateAllPairs(reg, ws, static_cast<uint64_t>(sc.id), depl_peak, -1, -1);

    int64_t final_pending = rq.small_pending + rq.large_pending;
    bool forage_ok = (init_forage + regrown_tot) == (grazed_tot + trampled_tot + forage_stock);
    bool herd_ok = (init_pending + sched_tot) == (admitted_tot + trespass_tot + final_pending);
    bool slot_ok = (init_free_slots + opened_tot) == (used_tot + idle_tot + free_slots);

    ScenarioResult res{};
    res.spec = sc;
    res.init_forage_unit = init_forage;
    res.regrown_forage_unit = regrown_tot;
    res.grazed_forage_unit = grazed_tot;
    res.trampled_lost_forage_unit = trampled_tot;
    res.final_forage_unit = forage_stock;

    res.init_pending_herd_unit = init_pending;
    res.scheduled_herd_unit = sched_tot;
    res.admitted_herd_unit = admitted_tot;
    res.trespass_herd_unit = trespass_tot;
    res.final_pending_herd_unit = final_pending;

    res.init_free_slot_unit = init_free_slots;
    res.opened_slot_unit = opened_tot;
    res.used_slot_unit = used_tot;
    res.idle_lost_slot_unit = idle_tot;
    res.final_free_slot_unit = free_slots;

    res.forage_depletion_peak_ratio = depl_peak;
    res.grazing_wait_tick = static_cast<double>(rq.total_wait_accum) / static_cast<double>(NUM_TICKS);
    res.small_flock_wait_tick = static_cast<double>(rq.small_wait_accum) / static_cast<double>(NUM_TICKS);
    res.trespass_wait_tick = static_cast<double>(tres_wait_accum) / static_cast<double>(NUM_TICKS);
    res.no_show_idle_slot_unit = no_show_tot;
    res.winter_idle_slot_unit = winter_idle_tot;
    res.water_stress_ratio = water_stress_sum / static_cast<double>(NUM_TICKS);
    res.commons_access_gap_ratio = gap_sum / static_cast<double>(NUM_TICKS);
    res.median_recovery_tick = med_rec;
    res.pair_coupling_score = pa.coupling_score;

    res.expected_pairs = pa.expected_pairs;
    res.observed_pairs = pa.observed_pairs;
    res.missing_pairs = pa.missing_pairs;
    res.self_pairs = pa.self_pairs;
    res.forage_ledger_ok = forage_ok;
    res.herd_ledger_ok = herd_ok;
    res.slot_ledger_ok = slot_ok;
    return res;
}

std::vector<ScenarioResult> run_parallel(
    const Registry& reg,
    const std::vector<ScenarioSpec>& specs,
    int workers
) {
    if (workers < 1) workers = 1;
    const size_t n = specs.size();
    std::vector<ScenarioResult> out(n);
    if (workers == 1 || n < static_cast<size_t>(workers)) {
        WorkerScratch ws;
        for (size_t i = 0; i < n; ++i) {
            out[i] = run_scenario(reg, ws, specs[i]);
        }
        return out;
    }

    std::vector<std::thread> threads;
    threads.reserve(static_cast<size_t>(workers));
    for (int w = 0; w < workers; ++w) {
        size_t s = (n * static_cast<size_t>(w)) / static_cast<size_t>(workers);
        size_t e = (n * static_cast<size_t>(w + 1)) / static_cast<size_t>(workers);
        threads.emplace_back([&, s, e]() {
            WorkerScratch ws;
            for (size_t i = s; i < e; ++i) {
                out[i] = run_scenario(reg, ws, specs[i]);
            }
        });
    }
    for (auto& th : threads) th.join();
    return out;
}

} // namespace allmend
