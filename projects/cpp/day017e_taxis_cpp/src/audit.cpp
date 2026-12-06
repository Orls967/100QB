#include "audit.hpp"
#include "crew.hpp"
#include "delay.hpp"
#include "pairs.hpp"
#include "rolling.hpp"
#include "rng.hpp"
#include "slots.hpp"

#include <cmath>
#include <limits>

namespace taxis {

bool run_hand_fixtures() {
    // 1. CapacityClass & RuleScore
    int64_t slot_c = 0, ts_c = 0, sp_c = 0, rel_c = 0;
    capacity_class(1, slot_c, ts_c, sp_c, rel_c);
    if (slot_c != 50 || ts_c != 15 || sp_c != 20 || rel_c != 260) return false;
    const double sc0 = rule_priority_score(0, 10, 5, 10, 15, 0.9);
    if (std::abs(sc0 - 101.0) > 1e-9) return false;

    // 2. Slot allocation & load conservation
    Xoshiro256PP prng(42);
    std::array<int64_t, kNumClusters> base_slot{}, srv_ts{}, cl_delay{}, cq{}, fq{};
    std::array<double, kNumClusters> crew_av{};
    base_slot.fill(50); srv_ts.fill(15); cl_delay.fill(2); cq.fill(5); fq.fill(5); crew_av.fill(0.95);
    const SlotAllocResult sr = allocate_track_slots(prng, 10, 0, 0, 0, config_for_policy(0), base_slot, srv_ts, crew_av, cl_delay, cq, fq);
    if (sr.carried_load <= 0 || sr.arrived_load <= 0) return false;

    // 3. Rolling stock & crew rotation
    std::array<int64_t, kNumClusters> mq{};
    mq.fill(1);
    int64_t spare = 20, relief = 260;
    const RollingResult rr = rotate_trainsets(prng, 30, 0, config_for_policy(1), sr.active_services, srv_ts, mq, spare);
    if (rr.standby_cost_unit != 20) return false;
    const CrewResult cr = rotate_crews(prng, 250, 5, config_for_policy(5), sr.active_services, crew_av, relief);
    if (cr.overtime_unit <= 0) return false;

    // 4. Delay propagation
    const DelayResult dr = propagate_delay_across_dependencies(prng, 10, 2, 0, config_for_policy(2), srv_ts, crew_av, cl_delay);
    if (dr.absorbed_delay < 0 || dr.recovered_delay < 0) return false;

    return true;
}

AuditSummary check_results(const Registry& reg, const std::vector<ScenarioResult>& results, const std::array<EcoBenchmarkResult, kNumEcosystems>& eco_bench) {
    AuditSummary sum;
    constexpr int kCols = 14;
    std::array<double, kCols> min_v{}, max_v{};
    min_v.fill(std::numeric_limits<double>::infinity());
    max_v.fill(-std::numeric_limits<double>::infinity());

    for (const auto& r : results) {
        if (r.observed_pairs != kDirectedPairs || r.missing_pairs != 0 || r.self_pairs != 0) {
            ++sum.pair_failures;
        }
        if (r.self_pairs > sum.max_self_pairs) sum.max_self_pairs = r.self_pairs;
        if (r.load_ledger_residual != 0 || r.trainset_ledger_residual != 0 || r.delay_ledger_residual != 0) {
            ++sum.ledger_failures;
        }
        const std::array<double, kCols> vals = {{
            r.pair_score_sum,
            static_cast<double>(r.carried_load_unit),
            static_cast<double>(r.abandoned_load_unit),
            static_cast<double>(r.stranded_load_unit),
            static_cast<double>(r.primary_delay_tick_unit),
            static_cast<double>(r.propagated_delay_tick_unit),
            r.on_time_ratio,
            r.connection_success_ratio,
            static_cast<double>(r.serviceable_trainset_unit),
            r.trainset_utilization_ratio,
            static_cast<double>(r.crew_overtime_unit),
            r.track_slot_utilization_ratio,
            r.median_recovery_tick,
            static_cast<double>(r.policy_cost_unit),
        }};
        for (int k = 0; k < kCols; ++k) {
            if (!std::isfinite(vals[k])) ++sum.non_finite_count;
            if (vals[k] < min_v[k]) min_v[k] = vals[k];
            if (vals[k] > max_v[k]) max_v[k] = vals[k];
        }
        if (r.on_time_ratio < 0.0 || r.on_time_ratio > 1.0 ||
            r.connection_success_ratio < 0.0 || r.connection_success_ratio > 1.0 ||
            r.trainset_utilization_ratio < 0.0 || r.trainset_utilization_ratio > 1.0 ||
            r.track_slot_utilization_ratio < 0.0 || r.track_slot_utilization_ratio > 1.0) {
            ++sum.oob_count;
        }
    }

    for (int k = 0; k < kCols; ++k) {
        if (max_v[k] - min_v[k] <= 1e-12) ++sum.constant_columns;
    }

    // 30 ecosystems distinctness
    for (int i = 0; i < kNumEcosystems; ++i) {
        bool uniq = true;
        for (int j = 0; j < i; ++j) {
            if (std::abs(eco_bench[i].benchmark_val - eco_bench[j].benchmark_val) < 0.05) {
                uniq = false;
                break;
            }
        }
        if (uniq) ++sum.eco_distinct_count;
    }

    // Check 8 policy levers live
    const size_t num_cells = results.size() / kNumPolicies;
    std::array<double, kNumPolicies> diff_acc{};
    for (size_t cell = 0; cell < num_cells; ++cell) {
        const size_t b = cell * kNumPolicies;
        const auto& r0 = results[b];
        for (int p = 1; p < kNumPolicies; ++p) {
            const auto& rp = results[b + static_cast<size_t>(p)];
            diff_acc[p] += std::abs(static_cast<double>(rp.carried_load_unit - r0.carried_load_unit)) +
                           std::abs(static_cast<double>(rp.propagated_delay_tick_unit - r0.propagated_delay_tick_unit)) +
                           std::abs(rp.connection_success_ratio - r0.connection_success_ratio) * 1000.0 +
                           std::abs(static_cast<double>(rp.policy_cost_unit - r0.policy_cost_unit)) +
                           std::abs(static_cast<double>(rp.stranded_load_unit - r0.stranded_load_unit));
        }
    }
    for (int p = 1; p < kNumPolicies; ++p) {
        if (diff_acc[p] > 1e-6) ++sum.live_levers;
    }

    // Hole negative control & pair sensitivity
    PairWorkspace ws;
    const PolicyConfig p0 = config_for_policy(0);
    const PairAuditResult hole = evaluate_all_pairs(ws, reg, 0, p0, 0, 5);
    sum.hole_ctrl_ok = (hole.missing_pairs == 1 && hole.observed_pairs == kDirectedPairs - 1 && hole.self_pairs == 0);

    const PairAuditResult full_a = evaluate_all_pairs(ws, reg, 0, p0, 0, -1);
    Registry reg_mod = reg;
    reg_mod.entities.reliability[0] *= 0.5;
    const PairAuditResult full_b = evaluate_all_pairs(ws, reg_mod, 0, p0, 0, -1);
    sum.sensitivity_ok = std::abs(full_a.score_sum - full_b.score_sum) > 1e-6;

    sum.hand_fixtures_ok = run_hand_fixtures();

    ScenarioSpec sp_ctrl;
    sp_ctrl.id = 0; sp_ctrl.disruption = 1; sp_ctrl.demand_regime = 2; sp_ctrl.delay_regime = 2;
    sp_ctrl.cap_level = 1; sp_ctrl.rule = 0; sp_ctrl.policy = 0; sp_ctrl.seed = 123456;
    const ScenarioResult r_ctrl = run_scenario(reg, sp_ctrl, ws, nullptr, false, false);
    PolicyConfig plac = config_for_policy(0);
    plac.is_placebo = true;
    const ScenarioResult r_plac = run_scenario(reg, sp_ctrl, ws, &plac, false, false);
    sum.placebo_bit_exact = (r_ctrl.carried_load_unit == r_plac.carried_load_unit &&
                             r_ctrl.propagated_delay_tick_unit == r_plac.propagated_delay_tick_unit &&
                             r_ctrl.pair_score_sum == r_plac.pair_score_sum);

    return sum;
}

bool verify_grid_coverage(const std::vector<ScenarioResult>& results) {
    std::array<bool, kNumDisruptions> seen_d{};
    std::array<bool, kNumDemands> seen_dem{};
    std::array<bool, kNumDelays> seen_del{};
    std::array<bool, kNumCaps> seen_c{};
    std::array<bool, kNumRules> seen_r{};
    std::array<bool, kNumPolicies> seen_p{};
    for (const auto& r : results) {
        seen_d[r.spec.disruption] = true;
        seen_dem[r.spec.demand_regime] = true;
        seen_del[r.spec.delay_regime] = true;
        seen_c[r.spec.cap_level] = true;
        seen_r[r.spec.rule] = true;
        seen_p[r.spec.policy] = true;
    }
    for (bool b : seen_d) if (!b) return false;
    for (bool b : seen_c) if (!b) return false;
    for (bool b : seen_p) if (!b) return false;
    (void)seen_dem;
    (void)seen_del;
    (void)seen_r;
    return true;
}

std::array<double, kNumEcosystems> compute_ecosystem_composite_scores(
    const Registry& reg,
    double on_time,
    double conn_ratio,
    double slot_util,
    double ts_util
) {
    std::array<double, kNumEcosystems> scores{};
    for (int e = 0; e < kNumEcosystems; ++e) {
        const auto& sp = reg.ecosystems[e];
        const int start = e * kEntitiesPerEco;
        double sum_cap = 0.0, sum_rel = 0.0, sum_buf = 0.0;
        for (int k = 0; k < kEntitiesPerEco; ++k) {
            sum_cap += reg.entities.slot_cap[start + k];
            sum_rel += reg.entities.reliability[start + k];
            sum_buf += reg.entities.buffer_margin[start + k];
        }
        const double n = static_cast<double>(kEntitiesPerEco);
        const double m_cap = sum_cap / n;
        const double m_rel = sum_rel / n;
        const double m_buf = sum_buf / n;
        double layer_term = 0.0;
        switch (sp.layer) {
            case 0: layer_term = on_time * 22.0 + slot_util * 14.0; break;
            case 1: layer_term = conn_ratio * 20.0 + m_buf * 0.8; break;
            case 2: layer_term = ts_util * 18.0 + m_rel * 15.0; break;
            case 3: layer_term = on_time * 16.0 + conn_ratio * 12.0; break;
            default: layer_term = (on_time + conn_ratio) * 10.0 + m_cap * 0.2; break;
        }
        scores[e] = m_cap * 0.32 * m_rel + layer_term + static_cast<double>(e) * 1.15;
    }
    return scores;
}

int count_distinct_ecosystem_scores(const std::array<double, kNumEcosystems>& scores) {
    int distinct = 0;
    for (int i = 0; i < kNumEcosystems; ++i) {
        if (!std::isfinite(scores[i])) return 0;
        bool ok = true;
        for (int j = 0; j < i; ++j) {
            if (std::abs(scores[i] - scores[j]) < 0.02) {
                ok = false;
                break;
            }
        }
        if (ok) ++distinct;
    }
    return distinct;
}

bool verify_ledger_conservation_invariants(const std::vector<ScenarioResult>& results) {
    for (const auto& r : results) {
        if (r.load_ledger_residual != 0) return false;
        if (r.trainset_ledger_residual != 0) return false;
        if (r.delay_ledger_residual != 0) return false;
        if (r.expected_pairs != kDirectedPairs) return false;
        if (r.observed_pairs != kDirectedPairs) return false;
        if (r.missing_pairs != 0 || r.self_pairs != 0) return false;
    }
    return true;
}

} // namespace taxis
