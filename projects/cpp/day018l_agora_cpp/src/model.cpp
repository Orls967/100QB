#include "model.hpp"
#include "customers.hpp"
#include "enforcement.hpp"
#include "permits.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include "slots.hpp"
#include <algorithm>
#include <thread>

namespace agora {

void RunScenario(
    std::size_t scenario_id,
    const Registry& reg,
    WorkerScratch& scratch,
    bool collect_trace,
    bool placebo_zero_label,
    ScenarioRow& out_row,
    std::vector<TraceEntry>& out_traces
) {
    ScenarioConfig sc = DecodeScenario(scenario_id);
    if (placebo_zero_label) {
        sc.policy = 0;
    }
    const CapacitySpec cap = GetCapacitySpec(sc.cap_level);
    Xoshiro256Pp rng(CrnSeed(sc.crn_base_id));

    for (std::size_t c = 0; c < kNumClusters; ++c) {
        scratch.vacant_slots[c] = (c == 0) ? cap.init_vacant_slots : 0;
        scratch.browsing_customers[c] = (c == 0) ? cap.init_browsing_cust : 0;
        scratch.valid_permits[c] = (c == 0) ? cap.init_valid_permits : 0;
    }
    const int64_t init_slots = cap.init_vacant_slots;
    const int64_t init_cust = cap.init_browsing_cust;
    const int64_t init_perm = cap.init_valid_permits;

    int64_t rel_tot = 0, alloc_tot = 0, with_tot = 0;
    int64_t arr_tot = 0, pur_tot = 0, dep_tot = 0;
    int64_t iss_tot = 0, exp_tot = 0, rev_tot = 0;

    double comp_sum = 0.0;
    double exit_sum = 0.0;
    double fee_sum = 0.0;
    double excl_sum = 0.0;
    double util_sum = 0.0;
    double disrupt_sum = 0.0;
    double eq_sum = 0.0;
    double vac_sum = 0.0;

    for (std::size_t tick = 0; tick < kNumTimeSteps; ++tick) {
        const EnforcementEnv env = EvaluateEnforcementAndWeather(tick, sc, rng);
        const PermitTickOutcome p_out = IssueAndEnforcePermits(tick, sc, scratch.valid_permits, env.patrol_intensity, rng);
        const SlotTickOutcome s_out = AllocateStallSlots(tick, sc, scratch.vacant_slots, scratch.valid_permits, rng);
        const CustomerTickOutcome c_out = TurnOverCustomers(tick, sc, env, s_out, scratch.browsing_customers, rng);

        rel_tot += s_out.released_slots;
        alloc_tot += s_out.allocated_slots;
        with_tot += s_out.withdrawn_slots;

        arr_tot += c_out.arriving_customers;
        pur_tot += c_out.purchasing_customers;
        dep_tot += c_out.departed_customers;

        iss_tot += p_out.issued_permits;
        exp_tot += p_out.expired_permits;
        rev_tot += p_out.revoked_permits;

        comp_sum += p_out.compliance_ratio;
        exit_sum += static_cast<double>(p_out.vendor_exits);
        fee_sum += p_out.fee_revenue;
        excl_sum += p_out.small_vendor_exclusion;
        util_sum += s_out.slot_utilization;
        disrupt_sum += s_out.setup_disruption;
        eq_sum += c_out.revenue_equity_gap;

        int64_t cur_vac = 0;
        for (std::size_t c = 0; c < kNumClusters; ++c) {
            cur_vac += scratch.vacant_slots[c];
        }
        vac_sum += static_cast<double>(cur_vac);

        if (collect_trace && tick % 21 == 0) {
            const char* tag = (p_out.revoked_permits > 0) ? "permit_revoked"
                : ((s_out.withdrawn_slots > 0) ? "slot_withdrawn" : "market_turnover");
            out_traces.push_back(TraceEntry{
                scenario_id,
                tick,
                0,
                scratch.vacant_slots[0],
                scratch.browsing_customers[0],
                scratch.valid_permits[0],
                tag,
            });
        }
    }

    int64_t final_slots = 0, final_cust = 0, final_perm = 0;
    for (std::size_t c = 0; c < kNumClusters; ++c) {
        final_slots += scratch.vacant_slots[c];
        final_cust += scratch.browsing_customers[c];
        final_perm += scratch.valid_permits[c];
    }

    const int64_t slot_res = (init_slots + rel_tot) - (alloc_tot + with_tot + final_slots);
    const int64_t cust_res = (init_cust + arr_tot) - (pur_tot + dep_tot + final_cust);
    const int64_t perm_res = (init_perm + iss_tot) - (exp_tot + rev_tot + final_perm);

    const AllPairsResult pairs_res = EvaluateAllPairs(reg, scenario_id, scratch, false, 0, 0);

    const double steps_f = static_cast<double>(kNumTimeSteps);
    out_row = ScenarioRow{
        scenario_id,
        sc.disruption,
        sc.foot_regime,
        sc.permit_regime,
        sc.cap_level,
        sc.rule,
        sc.policy,
        static_cast<double>(pur_tot),
        static_cast<double>(dep_tot),
        static_cast<double>(alloc_tot),
        vac_sum / steps_f,
        comp_sum / steps_f,
        exit_sum,
        fee_sum,
        excl_sum / steps_f,
        util_sum / steps_f,
        disrupt_sum,
        eq_sum / steps_f,
        2.0 + (vac_sum / steps_f) * 0.04,
        pairs_res.pair_flux_index,
        slot_res,
        cust_res,
        perm_res,
        pairs_res.observed_pairs,
        pairs_res.missing_pairs,
        pairs_res.self_pairs,
    };
}

void RunParallel(
    const std::vector<std::size_t>& scenario_ids,
    std::size_t workers,
    const Registry& reg,
    bool collect_sentinel_traces,
    std::vector<ScenarioRow>& out_rows,
    std::vector<TraceEntry>& out_traces
) {
    const std::size_t w = std::max<std::size_t>(1, workers);
    const std::size_t n = scenario_ids.size();
    const std::size_t chunk = (n + w - 1) / w;

    std::vector<std::vector<ScenarioRow>> chunk_rows(w);
    std::vector<std::vector<TraceEntry>> chunk_traces(w);
    std::vector<std::thread> threads;
    threads.reserve(w);

    for (std::size_t wi = 0; wi < w; ++wi) {
        const std::size_t start = wi * chunk;
        const std::size_t end = std::min(n, (wi + 1) * chunk);
        threads.emplace_back([&, wi, start, end]() {
            WorkerScratch scratch;
            chunk_rows[wi].resize(end > start ? (end - start) : 0);
            std::vector<TraceEntry> local_tr;
            for (std::size_t idx = start; idx < end; ++idx) {
                const std::size_t sid = scenario_ids[idx];
                const bool want_tr = collect_sentinel_traces && DecodeScenario(sid).is_sentinel;
                local_tr.clear();
                RunScenario(sid, reg, scratch, want_tr, false, chunk_rows[wi][idx - start], local_tr);
                if (!local_tr.empty()) {
                    chunk_traces[wi].insert(chunk_traces[wi].end(), local_tr.begin(), local_tr.end());
                }
            }
        });
    }

    for (auto& t : threads) {
        t.join();
    }

    out_rows.clear();
    out_rows.reserve(n);
    out_traces.clear();
    for (std::size_t wi = 0; wi < w; ++wi) {
        out_rows.insert(out_rows.end(), chunk_rows[wi].begin(), chunk_rows[wi].end());
        out_traces.insert(out_traces.end(), chunk_traces[wi].begin(), chunk_traces[wi].end());
    }
}

} // namespace agora
