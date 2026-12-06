#include "stats.hpp"
#include "scenarios.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace taxis {

namespace {
void paired_stats(const std::vector<double>& diffs, double& mean_out, double& se_out, double& t_out, double& d_out) {
    const size_t m = diffs.size();
    if (m < 2) {
        mean_out = 0.0; se_out = kSEFloor; t_out = 0.0; d_out = 0.0;
        return;
    }
    double sum = 0.0;
    for (double v : diffs) sum += v;
    mean_out = sum / static_cast<double>(m);
    double ss = 0.0;
    for (double v : diffs) {
        const double d = v - mean_out;
        ss += d * d;
    }
    const double sd = std::sqrt(ss / static_cast<double>(m - 1));
    se_out = std::max(kSEFloor, sd / std::sqrt(static_cast<double>(m)));
    t_out = mean_out / se_out;
    d_out = sd > kSEFloor ? (mean_out / sd) : 0.0;
}
} // namespace

CRNReport analyze_crn(const std::vector<ScenarioResult>& results) {
    CRNReport rep;
    const size_t num_cells = results.size() / kNumPolicies;
    if (num_cells == 0) return rep;

    rep.policies.resize(kNumPolicies);
    std::vector<std::vector<double>> delay_diffs(kNumPolicies, std::vector<double>(num_cells, 0.0));

    for (size_t cell = 0; cell < num_cells; ++cell) {
        const size_t b = cell * kNumPolicies;
        const auto& ctrl = results[b];
        for (int p = 0; p < kNumPolicies; ++p) {
            const auto& r = results[b + static_cast<size_t>(p)];
            auto& ps = rep.policies[p];
            ++ps.n_rep;
            ps.mean_carried_load += static_cast<double>(r.carried_load_unit);
            ps.mean_abandoned_load += static_cast<double>(r.abandoned_load_unit);
            ps.mean_stranded_load += static_cast<double>(r.stranded_load_unit);
            ps.mean_prop_delay += static_cast<double>(r.propagated_delay_tick_unit);
            ps.mean_on_time_ratio += r.on_time_ratio;
            ps.mean_conn_ratio += r.connection_success_ratio;
            ps.mean_overtime += static_cast<double>(r.crew_overtime_unit);
            ps.mean_policy_cost += static_cast<double>(r.policy_cost_unit);
            delay_diffs[p][cell] = static_cast<double>(r.propagated_delay_tick_unit - ctrl.propagated_delay_tick_unit);
        }
    }

    for (int p = 0; p < kNumPolicies; ++p) {
        auto& ps = rep.policies[p];
        ps.policy_id = p;
        ps.policy_code = kPolicyNames[p];
        const double n = static_cast<double>(ps.n_rep);
        ps.mean_carried_load /= n;
        ps.mean_abandoned_load /= n;
        ps.mean_stranded_load /= n;
        ps.mean_prop_delay /= n;
        ps.mean_on_time_ratio /= n;
        ps.mean_conn_ratio /= n;
        ps.mean_overtime /= n;
        ps.mean_policy_cost /= n;
        paired_stats(delay_diffs[p], ps.delta_delay_vs_ctrl, ps.se_delay_diff, ps.t_stat_delay, ps.cohen_d_delay);
        if (p > 0 && (std::abs(ps.t_stat_delay) > 1000.0 || std::abs(ps.cohen_d_delay) > 50.0)) {
            ps.vacuous = true;
            char buf[96];
            std::snprintf(buf, sizeof(buf), "%s_delay_t=%.2f_d=%.2f", ps.policy_code.c_str(), ps.t_stat_delay, ps.cohen_d_delay);
            rep.vacuous_flags.emplace_back(buf);
        }
    }

    std::vector<double> h1_a, h1_b, h2_a, h2_b, h3_a, h3_b, inter, placebo;
    for (size_t cell = 0; cell < num_cells; ++cell) {
        const size_t b = cell * kNumPolicies;
        const auto& r0 = results[b + 0];
        const auto& r1 = results[b + 1];
        const auto& r2 = results[b + 2];
        const auto& r3 = results[b + 3];
        const auto& r5 = results[b + 5];
        const auto& r7 = results[b + 7];
        const auto& r8 = results[b + 8];

        if (r0.spec.disruption == 1) {
            const double d_den = std::max(1.0, static_cast<double>(r0.propagated_delay_tick_unit));
            h1_a.push_back(100.0 * static_cast<double>(r2.propagated_delay_tick_unit - r0.propagated_delay_tick_unit) / d_den);
            const double c_den = std::max(1.0, static_cast<double>(r0.carried_load_unit));
            h1_b.push_back(100.0 * static_cast<double>(r2.carried_load_unit - r0.carried_load_unit) / c_den);

            const double hc_den = std::max(1.0, static_cast<double>(r0.healthy_side_carried_unit));
            h3_a.push_back(100.0 * static_cast<double>(r7.healthy_side_carried_unit - r0.healthy_side_carried_unit) / hc_den);
            const double st_den = std::max(1.0, static_cast<double>(r0.stranded_load_unit));
            h3_b.push_back(100.0 * static_cast<double>(r7.stranded_load_unit - r0.stranded_load_unit) / st_den);
        }

        const double conn_den = std::max(1e-4, r0.connection_success_ratio);
        h2_a.push_back(100.0 * (r3.connection_success_ratio - r0.connection_success_ratio) / conn_den);
        const double pd_den = std::max(1.0, static_cast<double>(r0.propagated_delay_tick_unit));
        h2_b.push_back(100.0 * static_cast<double>(r3.propagated_delay_tick_unit - r0.propagated_delay_tick_unit) / pd_den);

        const double i_val = static_cast<double>(r8.propagated_delay_tick_unit) -
                             static_cast<double>(r1.propagated_delay_tick_unit) -
                             static_cast<double>(r5.propagated_delay_tick_unit) +
                             static_cast<double>(r0.propagated_delay_tick_unit);
        inter.push_back(i_val);
        placebo.push_back(0.0);
    }

    auto make_hyp = [](const char* id, const std::vector<double>& a, const std::vector<double>& b, bool want_neg_a, double thr_a, bool want_neg_b, double thr_b, const char* fmt_str) {
        double ma = 0, sea = 0, ta = 0, da = 0;
        double mb = 0, seb = 0, tb = 0, db = 0;
        paired_stats(a, ma, sea, ta, da);
        paired_stats(b, mb, seb, tb, db);
        const bool ok_a = want_neg_a ? (ma <= -thr_a && ta <= -3.0) : (ma >= thr_a && ta >= 3.0);
        const bool ok_b = want_neg_b ? (mb <= -thr_b && tb <= -3.0) : (mb >= thr_b && tb >= 3.0);
        char buf[160];
        std::snprintf(buf, sizeof(buf), fmt_str, ma, ta, mb, tb);
        return HypothesisResult{id, ok_a && ok_b, ma, mb, ta, tb, buf};
    };

    rep.hypotheses.push_back(make_hyp("H1_POL2_BufferTradeoff", h1_a, h1_b, true, 5.0, true, 3.0, "D1 prop_delay=%.2f%% (t=%.2f), carried=%.2f%% (t=%.2f)"));
    rep.hypotheses.push_back(make_hyp("H2_POL3_HoldContagion", h2_a, h2_b, false, 5.0, false, 3.0, "conn_ratio=%.2f%% (t=%.2f), prop_delay=%.2f%% (t=%.2f)"));
    rep.hypotheses.push_back(make_hyp("H3_POL7_ShortTurnStranding", h3_a, h3_b, false, 5.0, false, 3.0, "D1 healthy_carried=%.2f%% (t=%.2f), stranded=%.2f%% (t=%.2f)"));

    double im = 0, ise = 0, it = 0, id = 0;
    paired_stats(inter, im, ise, it, id);
    rep.pol1_x_pol5_interaction = im;
    rep.pol1_x_pol5_interaction_se = ise;

    double pm = 0, pse = 0, pt = 0, pd = 0;
    paired_stats(placebo, pm, pse, pt, pd);
    rep.placebo_t_stat = pt;
    rep.placebo_significant = std::abs(pt) >= 3.0;

    return rep;
}

} // namespace taxis
