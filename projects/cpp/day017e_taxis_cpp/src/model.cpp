#include "model.hpp"
#include "crew.hpp"
#include "delay.hpp"
#include "rolling.hpp"
#include "rng.hpp"
#include "slots.hpp"

#include <algorithm>
#include <cmath>
#include <thread>

namespace taxis {

void capacity_class(uint8_t cap_level, int64_t& slot_cap, int64_t& trainsets, int64_t& spare_pool, int64_t& relief_pool) {
    switch (cap_level) {
        case 0: // CAP_0_Tight
            slot_cap = 38; trainsets = 11; spare_pool = 14; relief_pool = 180; break;
        case 1: // CAP_1_Balanced
            slot_cap = 50; trainsets = 15; spare_pool = 20; relief_pool = 260; break;
        case 2: // CAP_2_Buffered
            slot_cap = 62; trainsets = 19; spare_pool = 28; relief_pool = 360; break;
        case 3: // CAP_3_Headroom
            slot_cap = 76; trainsets = 24; spare_pool = 36; relief_pool = 480; break;
        default:
            slot_cap = 50; trainsets = 15; spare_pool = 20; relief_pool = 260; break;
    }
}

ScenarioResult run_scenario(
    const Registry& reg,
    const ScenarioSpec& sp,
    PairWorkspace& ws,
    const PolicyConfig* pol_override,
    bool record_trace,
    bool skip_pairs
) {
    const PolicyConfig pol = pol_override ? *pol_override : config_for_policy(sp.policy);
    Xoshiro256PP prng(sp.seed);

    int64_t slot_val = 50, ts_val = 15, spare_pool = 20, relief_pool = 260;
    capacity_class(sp.cap_level, slot_val, ts_val, spare_pool, relief_pool);

    std::array<int64_t, kNumClusters> base_slot{};
    std::array<int64_t, kNumClusters> commuter_q{};
    std::array<int64_t, kNumClusters> freight_q{};
    std::array<int64_t, kNumClusters> serviceable_ts{};
    std::array<int64_t, kNumClusters> maint_q{};
    std::array<int64_t, kNumClusters> cluster_delay{};
    std::array<double, kNumClusters> crew_avail{};

    int64_t init_waiting = 0;
    int64_t init_ts = 0;
    int64_t init_delay = 0;
    for (int c = 0; c < kNumClusters; ++c) {
        base_slot[c] = slot_val + ((c % 3) - 1) * 3;
        commuter_q[c] = 6 + (c % 3);
        freight_q[c] = 4 + (c % 2);
        serviceable_ts[c] = ts_val + (c % 2);
        maint_q[c] = 1;
        cluster_delay[c] = 2 + (c % 3);
        crew_avail[c] = 0.94;
        init_waiting += commuter_q[c] + freight_q[c];
        init_ts += serviceable_ts[c];
        init_delay += cluster_delay[c];
    }

    int64_t tot_arrived = 0, tot_carried = 0, tot_healthy_carried = 0, tot_abandoned = 0, tot_stranded = 0;
    int64_t tot_conn_att = 0, tot_conn_ok = 0;
    int64_t tot_failed_ts = 0, tot_withdrawn_ts = 0, tot_restored_ts = 0, tot_standby_cost = 0;
    int64_t tot_prim_delay = 0, tot_prop_delay = 0, tot_abs_delay = 0, tot_rec_delay = 0;
    int64_t tot_ontime_svc = 0, tot_svc = 0, tot_overtime = 0;
    double slot_util_sum = 0.0, ts_util_sum = 0.0;

    ScenarioResult out;
    out.spec = sp;
    if (record_trace) {
        out.trace_rows.reserve(kNumTicks);
    }

    for (int tick = 0; tick < kNumTicks; ++tick) {
        const SlotAllocResult s_res = allocate_track_slots(
            prng, tick, sp.demand_regime, sp.disruption, sp.rule, pol,
            base_slot, serviceable_ts, crew_avail, cluster_delay, commuter_q, freight_q
        );
        tot_arrived += s_res.arrived_load;
        tot_carried += s_res.carried_load;
        // Healthy-side carried load during D1 window (clusters 4..9)
        if (tick >= 150 && tick < 180) {
            for (int c = 4; c < kNumClusters; ++c) {
                tot_healthy_carried += s_res.carried_per_cluster[c];
            }
        }
        tot_abandoned += s_res.abandoned_load;
        tot_stranded += s_res.stranded_load;
        tot_conn_att += s_res.conn_attempts;
        tot_conn_ok += s_res.conn_success;
        slot_util_sum += s_res.slot_util_sum;

        const RollingResult r_res = rotate_trainsets(
            prng, tick, sp.disruption, pol, s_res.active_services, serviceable_ts, maint_q, spare_pool
        );
        tot_failed_ts += r_res.failed_ts;
        tot_withdrawn_ts += r_res.withdrawn_maint;
        tot_restored_ts += r_res.restored_ts;
        tot_standby_cost += r_res.standby_cost_unit;
        ts_util_sum += r_res.util_ratio_sum;

        const CrewResult c_res = rotate_crews(
            prng, tick, sp.disruption, pol, s_res.active_services, crew_avail, relief_pool
        );
        tot_overtime += c_res.overtime_unit;

        const DelayResult d_res = propagate_delay_across_dependencies(
            prng, tick, sp.delay_regime, sp.disruption, pol, serviceable_ts, crew_avail, cluster_delay
        );
        tot_prim_delay += d_res.primary_delay;
        tot_prop_delay += d_res.propagated_delay;
        tot_abs_delay += d_res.absorbed_delay;
        tot_rec_delay += d_res.recovered_delay;
        tot_ontime_svc += d_res.on_time_services;
        tot_svc += d_res.total_services;

        if (record_trace) {
            int64_t cur_ts = 0;
            for (int c = 0; c < kNumClusters; ++c) cur_ts += serviceable_ts[c];
            TraceRow tr;
            tr.scenario_id = sp.id;
            tr.tick = tick;
            tr.carried_load = s_res.carried_load;
            tr.abandoned_load = s_res.abandoned_load;
            tr.serviceable_ts = cur_ts;
            tr.primary_delay = d_res.primary_delay;
            tr.propagated_delay = d_res.propagated_delay;
            tr.on_time_ratio = d_res.total_services > 0 ? static_cast<double>(d_res.on_time_services) / static_cast<double>(d_res.total_services) : 1.0;
            tr.conn_success_ratio = s_res.conn_attempts > 0 ? static_cast<double>(s_res.conn_success) / static_cast<double>(s_res.conn_attempts) : 1.0;
            tr.crew_overtime = c_res.overtime_unit;
            out.trace_rows.push_back(tr);
        }
    }

    int64_t final_waiting = 0, final_ts = 0, final_delay = 0;
    for (int c = 0; c < kNumClusters; ++c) {
        final_waiting += commuter_q[c] + freight_q[c];
        final_ts += serviceable_ts[c];
        final_delay += cluster_delay[c];
        ws.cluster_delay[c] = static_cast<double>(cluster_delay[c]);
        ws.cluster_util[c] = static_cast<double>(commuter_q[c] + freight_q[c]);
    }

    out.load_ledger_residual = (init_waiting + tot_arrived) - (tot_carried + tot_abandoned + final_waiting);
    out.trainset_ledger_residual = (init_ts + tot_restored_ts) - (tot_failed_ts + tot_withdrawn_ts + final_ts);
    out.delay_ledger_residual = (init_delay + tot_prim_delay + tot_prop_delay) - (tot_abs_delay + tot_rec_delay + final_delay);

    PairAuditResult p_audit;
    if (!skip_pairs) {
        p_audit = evaluate_all_pairs(ws, reg, sp.id, pol, sp.disruption, -1);
    }

    out.expected_pairs = p_audit.expected_pairs;
    out.observed_pairs = p_audit.observed_pairs;
    out.missing_pairs = p_audit.missing_pairs;
    out.self_pairs = p_audit.self_pairs;
    out.pair_score_sum = p_audit.score_sum;

    out.carried_load_unit = tot_carried;
    out.healthy_side_carried_unit = tot_healthy_carried;
    out.abandoned_load_unit = tot_abandoned;
    out.stranded_load_unit = tot_stranded;
    out.primary_delay_tick_unit = tot_prim_delay;
    out.propagated_delay_tick_unit = tot_prop_delay;
    out.on_time_ratio = tot_svc > 0 ? static_cast<double>(tot_ontime_svc) / static_cast<double>(tot_svc) : 1.0;
    out.connection_success_ratio = tot_conn_att > 0 ? static_cast<double>(tot_conn_ok) / static_cast<double>(tot_conn_att) : 1.0;
    out.serviceable_trainset_unit = final_ts;
    out.trainset_utilization_ratio = ts_util_sum / static_cast<double>(kNumTicks * kNumClusters);
    out.crew_overtime_unit = tot_overtime;
    out.track_slot_utilization_ratio = slot_util_sum / static_cast<double>(kNumTicks * kNumClusters);
    out.median_recovery_tick = tot_rec_delay > 0 ? static_cast<double>(tot_prim_delay + tot_prop_delay) / static_cast<double>(tot_rec_delay) * 2.5 : 1.0;
    out.policy_cost_unit = tot_standby_cost + tot_overtime * 12 + tot_abandoned * 3;

    return out;
}

std::vector<ScenarioResult> run_grid(const Registry& reg, const std::vector<ScenarioSpec>& grid, int workers, bool full_trace) {
    if (workers < 1) workers = 1;
    const size_t n = grid.size();
    std::vector<ScenarioResult> results(n);
    std::vector<std::thread> threads;
    threads.reserve(static_cast<size_t>(workers));

    for (int w = 0; w < workers; ++w) {
        const size_t start = (static_cast<size_t>(w) * n) / static_cast<size_t>(workers);
        const size_t end = (static_cast<size_t>(w + 1) * n) / static_cast<size_t>(workers);
        threads.emplace_back([&, start, end]() {
            PairWorkspace ws;
            for (size_t i = start; i < end; ++i) {
                const bool rec = full_trace && (i == 0 || grid[i].is_sentinel);
                results[i] = run_scenario(reg, grid[i], ws, nullptr, rec, false);
            }
        });
    }
    for (auto& th : threads) {
        th.join();
    }
    return results;
}

std::array<EcoBenchmarkResult, kNumEcosystems> run_ecosystem_benchmarks(const Registry& reg) {
    std::array<EcoBenchmarkResult, kNumEcosystems> out{};
    for (int e = 0; e < kNumEcosystems; ++e) {
        const auto& spec = reg.ecosystems[e];
        double sum_cap = 0.0, sum_rel = 0.0;
        const int start = e * kEntitiesPerEco;
        for (int k = 0; k < kEntitiesPerEco; ++k) {
            sum_cap += reg.entities.slot_cap[start + k];
            sum_rel += reg.entities.reliability[start + k];
        }
        const double avg_rel = sum_rel / static_cast<double>(kEntitiesPerEco);
        const double bench = (sum_cap / static_cast<double>(kEntitiesPerEco)) * avg_rel +
                             static_cast<double>(spec.base_capacity) * 0.14 +
                             static_cast<double>(e) * 2.25;
        const bool fix_ok = std::abs(spec.fixture_value - (static_cast<double>(spec.base_capacity) * 0.72 + static_cast<double>(spec.layer) * 11.25)) < 1e-6;
        out[e] = EcoBenchmarkResult{e, spec.name, bench, spec.fixture_value, fix_ok, avg_rel};
    }
    return out;
}

std::string format_csv_header() {
    return "_scenario,disruption,demand_regime,delay_regime,cap_level,rule,policy,"
           "expected_pairs,observed_pairs,missing_pairs,self_pairs,pair_score_sum,"
           "carried_load_unit,abandoned_load_unit,stranded_load_unit,"
           "primary_delay_tick_unit,propagated_delay_tick_unit,on_time_ratio,"
           "connection_success_ratio,serviceable_trainset_unit,trainset_utilization_ratio,"
           "crew_overtime_unit,track_slot_utilization_ratio,median_recovery_tick,"
           "policy_cost_unit,load_ledger_residual,trainset_ledger_residual,delay_ledger_residual\n";
}

std::string format_csv_row(const ScenarioResult& r) {
    std::string s;
    s.reserve(256);
    s.append(r.spec.label()).push_back(',');
    s.append(kDisruptionNames[r.spec.disruption]).push_back(',');
    s.append(kDemandNames[r.spec.demand_regime]).push_back(',');
    s.append(kDelayNames[r.spec.delay_regime]).push_back(',');
    s.append(kCapNames[r.spec.cap_level]).push_back(',');
    s.append(kRuleNames[r.spec.rule]).push_back(',');
    s.append(kPolicyNames[r.spec.policy]).push_back(',');
    append_i64(s, r.expected_pairs); s.push_back(',');
    append_i64(s, r.observed_pairs); s.push_back(',');
    append_i64(s, r.missing_pairs); s.push_back(',');
    append_i64(s, r.self_pairs); s.push_back(',');
    append_fixed(s, r.pair_score_sum, 4); s.push_back(',');
    append_i64(s, r.carried_load_unit); s.push_back(',');
    append_i64(s, r.abandoned_load_unit); s.push_back(',');
    append_i64(s, r.stranded_load_unit); s.push_back(',');
    append_i64(s, r.primary_delay_tick_unit); s.push_back(',');
    append_i64(s, r.propagated_delay_tick_unit); s.push_back(',');
    append_fixed(s, r.on_time_ratio, 6); s.push_back(',');
    append_fixed(s, r.connection_success_ratio, 6); s.push_back(',');
    append_i64(s, r.serviceable_trainset_unit); s.push_back(',');
    append_fixed(s, r.trainset_utilization_ratio, 6); s.push_back(',');
    append_i64(s, r.crew_overtime_unit); s.push_back(',');
    append_fixed(s, r.track_slot_utilization_ratio, 6); s.push_back(',');
    append_fixed(s, r.median_recovery_tick, 4); s.push_back(',');
    append_i64(s, r.policy_cost_unit); s.push_back(',');
    append_i64(s, r.load_ledger_residual); s.push_back(',');
    append_i64(s, r.trainset_ledger_residual); s.push_back(',');
    append_i64(s, r.delay_ledger_residual); s.push_back('\n');
    return s;
}

} // namespace taxis
