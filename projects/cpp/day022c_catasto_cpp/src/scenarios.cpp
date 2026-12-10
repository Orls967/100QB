#include "scenarios.hpp"

#include <chrono>
#include <cmath>
#include <thread>

namespace catasto {

std::vector<int> build_small_scenario_ids() {
    // 270 scenarios: D0, D3, D8 x CLM 0,1,2 x DAT 0,2 x CAP 1 x RULE 0 x POL 0..8
    std::vector<int> ids;
    ids.reserve(270);
    const int dists[3] = {0, 3, 8};
    const int clms[3] = {0, 1, 2};
    const int dats[2] = {0, 2};
    const int cap = 1;
    const int rule = 0;
    for (int d : dists) {
        for (int c : clms) {
            for (int dq : dats) {
                for (int p = 0; p < kNumPolicies; ++p) {
                    int sid = ((((d * kNumClaimRegimes + c) * kNumDataQualities + dq) * kNumCapacities + cap) * kNumRules + rule) * kNumPolicies + p;
                    ids.push_back(sid);
                }
            }
        }
    }
    return ids;
}

static bool is_finite_and_bounded(const ScenarioResult& r) {
    const double vals[15] = {
        r.overlap_area_ratio, r.dispute_open_peak_unit, r.resolution_time_tick,
        r.court_case_unit, r.mediation_success_ratio, r.boundary_error_ratio,
        r.survey_cost_unit, r.smallholder_filing_ratio, r.budget_deficit_unit,
        r.duplicate_title_unit, r.owner_loss_unit, r.backlog_clear_tick,
        r.registered_area_total, r.opened_cases_total, r.fee_income_total
    };
    for (double v : vals) {
        if (!std::isfinite(v)) return false;
        if (v < 0.0) return false;
    }
    if (r.overlap_area_ratio > 1.0 || r.mediation_success_ratio > 1.0 ||
        r.boundary_error_ratio > 1.0 || r.smallholder_filing_ratio > 1.0) {
        return false;
    }
    return true;
}

RunSummaryMetrics run_scenario_batch(
    const CadastralRegistry& reg,
    const EntitySoA& soa,
    const std::vector<int>& scenario_ids,
    int num_workers,
    bool collect_sentinel_traces) {
    auto t0 = std::chrono::steady_clock::now();

    int n = static_cast<int>(scenario_ids.size());
    int w = std::max(1, std::min(num_workers, n > 0 ? n : 1));

    RunSummaryMetrics summary{};
    summary.scenario_count = n;
    summary.results.resize(n);

    std::vector<uint64_t> w_pair_fail(w, 0);
    std::vector<uint64_t> w_ledger_fail(w, 0);
    std::vector<uint64_t> w_non_finite(w, 0);
    std::vector<uint64_t> w_oob(w, 0);
    std::vector<uint64_t> w_self(w, 0);
    std::vector<uint64_t> w_missing(w, 0);

    auto worker_fn = [&](int wid) {
        SimBuffers bufs;
        bufs.init();
        int start = (n * wid) / w;
        int end = (n * (wid + 1)) / w;
        for (int idx = start; idx < end; ++idx) {
            int sid = scenario_ids[idx];
            // Collect trace for reference scenario (idx == 0) and 1,280 sentinel scenarios (every 75th -> 1280 * 18 = 23040 records)
            bool want_trace = collect_sentinel_traces && (idx == 0 || (idx % 75 == 0 && (idx / 75) <= 1279));
            ScenarioResult res = simulate_scenario(reg, soa, bufs, sid, want_trace);
            if (res.observed_pairs != kExpectedDirectedPairs || res.missing_pairs != 0 || res.self_pairs != 0) {
                w_pair_fail[wid] += 1;
            }
            w_self[wid] += res.self_pairs;
            w_missing[wid] += res.missing_pairs;
            if (res.area_ledger_residual != 0 || res.case_ledger_residual != 0 || res.budget_ledger_residual != 0) {
                w_ledger_fail[wid] += 1;
            }
            if (!is_finite_and_bounded(res)) {
                w_non_finite[wid] += 1;
                w_oob[wid] += 1;
            }
            summary.results[idx] = std::move(res);
        }
    };

    if (w == 1) {
        worker_fn(0);
    } else {
        std::vector<std::thread> threads;
        threads.reserve(w);
        for (int wid = 0; wid < w; ++wid) {
            threads.emplace_back(worker_fn, wid);
        }
        for (auto& th : threads) {
            th.join();
        }
    }

    for (int wid = 0; wid < w; ++wid) {
        summary.pair_failures += w_pair_fail[wid];
        summary.ledger_failures += w_ledger_fail[wid];
        summary.non_finite_count += w_non_finite[wid];
        summary.out_of_bounds_count += w_oob[wid];
        summary.total_self_pairs += w_self[wid];
        summary.total_missing_pairs += w_missing[wid];
    }

    auto t1 = std::chrono::steady_clock::now();
    summary.sim_seconds = std::chrono::duration<double>(t1 - t0).count();
    return summary;
}

std::vector<double> run_ecosystem_benchmarks(
    const CadastralRegistry& reg,
    const EntitySoA& soa) {
    SimBuffers bufs;
    bufs.init();
    std::vector<double> scores(kNumEcosystems, 0.0);
    for (int e = 0; e < kNumEcosystems; ++e) {
        // Control scenario (sid = 0: D0, CLM_0, DAT_0, CAP_0, RULE_0, POL_0) filtered to ecosystem e
        ScenarioResult r = simulate_scenario(reg, soa, bufs, 0, false, false, false, e);
        scores[e] = r.boundary_error_ratio * 100.0 + r.overlap_area_ratio * 50.0 + r.survey_cost_unit * 0.01;
    }
    return scores;
}

}  // namespace catasto
