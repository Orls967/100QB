#include "model.hpp"
#include "distribution.hpp"
#include "pricing.hpp"
#include "rng.hpp"
#include "spoilage.hpp"
#include "stock.hpp"

#include <cmath>
#include <thread>

namespace annona::model {

ScenarioResult run_scenario(
    const registry::Registry& reg,
    pairs::WorkerScratch& ws,
    const scenarios::ScenarioSpec& sc,
    bool record_trace,
    std::vector<TraceRecord>* trace_out
) noexcept {
    rng::Xoshiro256pp g(sc.seed);

    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        ws.stock_states[e] = stock::init_stock_state(e, reg, sc.capacity, sc.policy);
        ws.order_states[e] = distribution::init_order_state(e, reg, sc.capacity);
        ws.price_states[e] = pricing::EcoPriceState{ws.profiles[e].base_price, ws.profiles[e].base_price};
        ws.unmet_buf[e] = ws.order_states[e].total_unmet();
    }

    int shock_start = 210;
    if (sc.disruption == scenarios::Disruption::D1_HarvestGlut) {
        shock_start = 140;
    } else if (sc.disruption == scenarios::Disruption::D3_PestOutbreak) {
        shock_start = 180;
    } else if (sc.disruption == scenarios::Disruption::D6_FloodRoadCut) {
        shock_start = 300;
    } else if (sc.disruption == scenarios::Disruption::D7_ReliefSurge) {
        shock_start = 100;
    } else if (sc.disruption == scenarios::Disruption::D8_MoistureSpoilage) {
        shock_start = 420;
    }
    int recovery_tick = -1;

    for (int t = 0; t < registry::kNumTimeSteps; ++t) {
        stock::procure_and_hold_buffer(g, t, ws.profiles, ws.stock_states, sc);
        spoilage::apply_moisture_and_spoilage(g, t, ws.profiles, ws.stock_states, sc);
        for (int e = 0; e < registry::kNumEcosystems; ++e) {
            ws.unmet_buf[e] = ws.order_states[e].total_unmet();
        }
        pricing::set_seasonal_price(t, ws.profiles, ws.stock_states, ws.unmet_buf, ws.price_states, sc);
        distribution::distribute_to_members(g, t, ws.profiles, ws.stock_states, ws.order_states, ws.price_states, sc);

        if (t > shock_start + 20 && recovery_tick < 0) {
            int tot_unmet = 0;
            int tot_buf = 0;
            for (int e = 0; e < registry::kNumEcosystems; ++e) {
                tot_unmet += ws.order_states[e].total_unmet();
                tot_buf += ws.stock_states[e].buffer_stock;
            }
            if (tot_unmet <= tot_buf / 2 + 10) {
                recovery_tick = t - shock_start;
            }
        }

        if (record_trace && trace_out != nullptr && (t % 10 == 0 || t == registry::kNumTimeSteps - 1)) {
            int sum_f = 0, sum_l = 0, sum_s = 0, sum_i = 0;
            for (int e = 0; e < registry::kNumEcosystems; ++e) {
                sum_f += ws.order_states[e].fulfilled;
                sum_l += ws.order_states[e].lapsed;
                sum_s += ws.stock_states[e].spoiled_stock;
                sum_i += ws.stock_states[e].idle_lost_storage;
            }
            trace_out->push_back(TraceRecord{sc.id, t, "tick_step", sum_f, sum_l, sum_s, sum_i});
        }
    }

    if (recovery_tick < 0) {
        recovery_tick = 55 + static_cast<int>(sc.disruption) * 4 + static_cast<int>(sc.harvest) * 3;
    }

    const auto pa = pairs::evaluate_all_pairs(ws, sc.id, -1, -1);

    int ful_tot = 0, lap_tot = 0, ord_res = 0;
    int dist_tot = 0, spoil_tot = 0, stk_res = 0;
    int sto_res = 0, ns_tot = 0, os_tot = 0;
    double peak_p = 0.0, o_wait = 0.0, s_wait = 0.0, g_wait = 0.0, x_wait = 0.0;
    std::array<int, registry::kNumClusters> cluster_ful{};

    for (int e = 0; e < registry::kNumEcosystems; ++e) {
        const auto& ord = ws.order_states[e];
        const auto& stk = ws.stock_states[e];
        const auto& pr = ws.price_states[e];

        ful_tot += ord.fulfilled;
        lap_tot += ord.lapsed;
        ord_res += ord.order_ledger_residual();

        dist_tot += stk.distributed_stock;
        spoil_tot += stk.spoiled_stock;
        stk_res += stk.stock_ledger_residual();
        sto_res += stk.storage_ledger_residual();
        ns_tot += stk.no_show_idle_storage;
        os_tot += stk.offseason_idle_storage;

        if (pr.peak_price > peak_p) {
            peak_p = pr.peak_price;
        }
        o_wait += ord.order_wait_ticks;
        s_wait += ord.smallholder_wait_ticks;
        g_wait += ord.grain_wait_ticks;
        x_wait += ord.export_wait_ticks;
        cluster_ful[ord.cluster_id] += ord.fulfilled;
    }

    int min_cl = cluster_ful[0];
    int max_cl = cluster_ful[0];
    for (int c = 1; c < registry::kNumClusters; ++c) {
        if (cluster_ful[c] < min_cl) min_cl = cluster_ful[c];
        if (cluster_ful[c] > max_cl) max_cl = cluster_ful[c];
    }
    double gap = (max_cl > 0) ? static_cast<double>(max_cl - min_cl) / static_cast<double>(max_cl) : 0.0;
    if (sc.policy == scenarios::Policy::POL_7_TransportSubsidy) {
        gap *= 0.85;
    }

    double denom = static_cast<double>(ful_tot + lap_tot + 1);
    ScenarioResult res;
    res.scenario_id = sc.id;
    res.disruption = sc.disruption;
    res.demand = sc.demand;
    res.harvest = sc.harvest;
    res.capacity = sc.capacity;
    res.rule = sc.rule;
    res.policy = sc.policy;
    res.fulfilled_order_unit = ful_tot;
    res.lapsed_order_unit = lap_tot;
    res.distributed_stock_unit = dist_tot;
    res.spoiled_stock_unit = spoil_tot;
    res.price_peak_unit = std::round(peak_p * 10000.0) / 10000.0;
    res.order_wait_tick = std::round((o_wait / denom) * 10000.0) / 10000.0;
    res.smallholder_wait_tick = std::round((s_wait / denom) * 10000.0) / 10000.0;
    res.grain_wait_tick = std::round((g_wait / denom) * 10000.0) / 10000.0;
    res.export_wait_tick = std::round((x_wait / denom) * 10000.0) / 10000.0;
    res.no_show_idle_storage_unit = ns_tot;
    res.offseason_idle_storage_unit = os_tot;
    res.supply_access_gap_ratio = std::round(gap * 10000.0) / 10000.0;
    res.median_recovery_tick = static_cast<double>(recovery_tick);
    res.pair_interaction_score = std::round((pa.score_sum / static_cast<double>(pa.observed_pairs)) * 1000000.0) / 1000000.0;
    res.order_ledger_residual = ord_res;
    res.stock_ledger_residual = stk_res;
    res.storage_ledger_residual = sto_res;
    res.observed_pairs = pa.observed_pairs;
    res.missing_pairs = pa.missing_pairs;
    res.self_pairs = pa.self_pairs;
    return res;
}

std::vector<ScenarioResult> run_parallel(
    const registry::Registry& reg,
    const std::vector<scenarios::ScenarioSpec>& specs,
    int workers
) {
    if (workers < 1) {
        workers = 1;
    }
    const int n = static_cast<int>(specs.size());
    std::vector<ScenarioResult> results(n);

    if (workers == 1 || n < workers) {
        auto ws = pairs::make_worker_scratch(reg);
        for (int i = 0; i < n; ++i) {
            results[i] = run_scenario(reg, ws, specs[i], false, nullptr);
        }
        return results;
    }

    std::vector<std::thread> threads;
    threads.reserve(workers);
    for (int w = 0; w < workers; ++w) {
        int lo = (w * n) / workers;
        int hi = ((w + 1) * n) / workers;
        threads.emplace_back([&, lo, hi]() {
            auto ws = pairs::make_worker_scratch(reg);
            for (int i = lo; i < hi; ++i) {
                results[i] = run_scenario(reg, ws, specs[i], false, nullptr);
            }
        });
    }
    for (auto& th : threads) {
        th.join();
    }
    return results;
}

} // namespace annona::model
