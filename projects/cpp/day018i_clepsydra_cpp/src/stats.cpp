#include "stats.hpp"
#include "scenarios.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace clepsydra {

static std::pair<double, double> mean_std(const std::vector<double>& v) {
    if (v.empty()) return {0.0, 0.0};
    double sum = 0.0;
    for (double x : v) sum += x;
    const double m = sum / static_cast<double>(v.size());
    if (v.size() < 2) return {m, 0.0};
    double vs = 0.0;
    for (double x : v) vs += (x - m) * (x - m);
    return {m, std::sqrt(vs / static_cast<double>(v.size() - 1))};
}

static void paired_stats(const std::vector<double>& ctrl, const std::vector<double>& treat,
                         double& md, double& se, double& t_stat, double& d_stat) {
    const std::size_t n = std::min(ctrl.size(), treat.size());
    if (n < 2) {
        md = 0.0; se = 1e-6; t_stat = 0.0; d_stat = 0.0;
        return;
    }
    std::vector<double> diffs(n);
    for (std::size_t i = 0; i < n; ++i) diffs[i] = treat[i] - ctrl[i];
    const auto [m_d, s_d] = mean_std(diffs);
    md = m_d;
    se = std::max(1e-6, s_d / std::sqrt(static_cast<double>(n)));
    t_stat = md / se;
    const auto [mc, sc] = mean_std(ctrl);
    const auto [mt, st] = mean_std(treat);
    (void)mc; (void)mt;
    const double pooled = std::max(1e-6, std::sqrt(0.5 * (sc * sc + st * st)));
    d_stat = md / pooled;
}

std::size_t count_constant_columns(const std::vector<ScenarioRow>& rows) {
    if (rows.size() < 2) return 0;
    auto get_col = [](const ScenarioRow& r, int k) -> double {
        switch (k) {
            case 0: return r.delivered_water_unit;
            case 1: return r.unmet_demand_unit;
            case 2: return r.desalinated_water_unit;
            case 3: return r.recycled_water_unit;
            case 4: return r.consumed_energy_unit;
            case 5: return r.energy_cost_unit;
            case 6: return r.brine_discharge_unit;
            case 7: return r.treatment_energy_unit;
            case 8: return r.peak_demand_unit;
            case 9: return r.equity_gap_ratio;
            case 10: return r.storage_utilization_ratio;
            case 11: return r.median_recovery_tick;
            default: return r.pair_flux_index;
        }
    };
    std::size_t const_cnt = 0;
    for (int k = 0; k < 13; ++k) {
        const double f0 = get_col(rows[0], k);
        bool eq = true;
        for (std::size_t i = 1; i < rows.size(); ++i) {
            if (std::abs(get_col(rows[i], k) - f0) > 1e-12) {
                eq = false;
                break;
            }
        }
        if (eq) ++const_cnt;
    }
    return const_cnt;
}

std::vector<PolicyCrnSummary> compute_policy_crn(const std::vector<ScenarioRow>& rows) {
    std::vector<std::vector<const ScenarioRow*>> by_pol(NUM_POLICIES);
    for (const auto& r : rows) by_pol[r.policy].push_back(&r);

    std::vector<double> ctrl_unmet;
    ctrl_unmet.reserve(by_pol[0].size());
    for (const auto* r : by_pol[0]) ctrl_unmet.push_back(r->unmet_demand_unit);

    std::vector<PolicyCrnSummary> out;
    out.reserve(NUM_POLICIES);
    for (std::size_t pid = 0; pid < NUM_POLICIES; ++pid) {
        const auto& grp = by_pol[pid];
        const double n = static_cast<double>(std::max<std::size_t>(1, grp.size()));
        double s_del = 0, s_unm = 0, s_des = 0, s_rec = 0, s_ce = 0, s_ec = 0, s_bd = 0, s_te = 0, s_pk = 0, s_eq = 0, s_su = 0, s_mr = 0;
        std::vector<double> unm_vals;
        unm_vals.reserve(grp.size());
        for (const auto* r : grp) {
            s_del += r->delivered_water_unit;
            s_unm += r->unmet_demand_unit;
            s_des += r->desalinated_water_unit;
            s_rec += r->recycled_water_unit;
            s_ce += r->consumed_energy_unit;
            s_ec += r->energy_cost_unit;
            s_bd += r->brine_discharge_unit;
            s_te += r->treatment_energy_unit;
            s_pk += r->peak_demand_unit;
            s_eq += r->equity_gap_ratio;
            s_su += r->storage_utilization_ratio;
            s_mr += r->median_recovery_tick;
            unm_vals.push_back(r->unmet_demand_unit);
        }
        double md = 0.0, se = 1e-6, t = 0.0, d = 0.0;
        if (pid > 0) paired_stats(ctrl_unmet, unm_vals, md, se, t, d);
        const double mean_unm = s_unm / n;
        const bool vac = (std::abs(t) > 1e3) || (std::abs(d) > 50.0);
        out.push_back(PolicyCrnSummary{
            pid, policy_name(pid), grp.size(),
            s_del / n, mean_unm, s_des / n, s_rec / n,
            s_ce / n, s_ec / n, s_bd / n, s_te / n,
            s_pk / n, s_eq / n, s_su / n, s_mr / n,
            se, mean_unm - 1.96 * se, mean_unm + 1.96 * se, t, d, vac
        });
    }
    return out;
}

void evaluate_hypotheses(
    const std::vector<ScenarioRow>& rows,
    std::vector<HypothesisCheck>& out_hyps,
    InteractionCheck& out_inter,
    std::vector<std::string>& out_vacuous) {

    out_hyps.clear();
    out_vacuous.clear();

    // H1_POL2_ReuseEnergy: On D1, POL_2 lowers desalinated_water_unit >= 5% and raises treatment_energy_unit >= 3%
    std::vector<double> d1_p0_a, d1_p2_a, d1_p0_b, d1_p2_b;
    for (const auto& r : rows) {
        if (r.disruption == 1 && r.policy == 0) {
            d1_p0_a.push_back(r.desalinated_water_unit);
            d1_p0_b.push_back(r.treatment_energy_unit);
        } else if (r.disruption == 1 && r.policy == 2) {
            d1_p2_a.push_back(r.desalinated_water_unit);
            d1_p2_b.push_back(r.treatment_energy_unit);
        }
    }
    double ma0 = mean_std(d1_p0_a).first, ma2 = mean_std(d1_p2_a).first;
    double mb0 = mean_std(d1_p0_b).first, mb2 = mean_std(d1_p2_b).first;
    double mda, sea, ta1, da1, mdb, seb, tb1, db1;
    paired_stats(d1_p0_a, d1_p2_a, mda, sea, ta1, da1);
    paired_stats(d1_p0_b, d1_p2_b, mdb, seb, tb1, db1);
    double pct_a1 = ma0 > 1e-9 ? (ma2 - ma0) / ma0 * 100.0 : 0.0;
    double pct_b1 = mb0 > 1e-9 ? (mb2 - mb0) / mb0 * 100.0 : 0.0;
    bool vac1 = std::abs(ta1) > 1e3 || std::abs(da1) > 50.0 || std::abs(tb1) > 1e3 || std::abs(db1) > 50.0;
    if (vac1) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "H1_POL2_ReuseEnergy: ta=%.2f tb=%.2f", ta1, tb1);
        out_vacuous.emplace_back(buf);
    }
    out_hyps.push_back(HypothesisCheck{
        "H1_POL2_ReuseEnergy",
        "On D1, POL_2 lowers desalinated_water_unit >= 5% and raises treatment_energy_unit >= 3%",
        pct_a1 <= -5.0 && pct_b1 >= 3.0 && std::abs(ta1) >= 3.0 && std::abs(tb1) >= 3.0,
        pct_a1, pct_b1, ta1, tb1, da1, db1, vac1
    });

    // H2_POL3_RenewableMismatch: All scenarios, POL_3 lowers energy_cost_unit >= 5% and raises unmet_demand_unit >= 3%
    std::vector<double> p0_a, p3_a, p0_b, p3_b;
    for (const auto& r : rows) {
        if (r.policy == 0) {
            p0_a.push_back(r.energy_cost_unit);
            p0_b.push_back(r.unmet_demand_unit);
        } else if (r.policy == 3) {
            p3_a.push_back(r.energy_cost_unit);
            p3_b.push_back(r.unmet_demand_unit);
        }
    }
    double m2a0 = mean_std(p0_a).first, m2a3 = mean_std(p3_a).first;
    double m2b0 = mean_std(p0_b).first, m2b3 = mean_std(p3_b).first;
    double ta2, da2, tb2, db2;
    paired_stats(p0_a, p3_a, mda, sea, ta2, da2);
    paired_stats(p0_b, p3_b, mdb, seb, tb2, db2);
    double pct_a2 = m2a0 > 1e-9 ? (m2a3 - m2a0) / m2a0 * 100.0 : 0.0;
    double pct_b2 = m2b0 > 1e-9 ? (m2b3 - m2b0) / m2b0 * 100.0 : 0.0;
    bool vac2 = std::abs(ta2) > 1e3 || std::abs(da2) > 50.0 || std::abs(tb2) > 1e3 || std::abs(db2) > 50.0;
    if (vac2) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "H2_POL3_RenewableMismatch: ta=%.2f tb=%.2f", ta2, tb2);
        out_vacuous.emplace_back(buf);
    }
    out_hyps.push_back(HypothesisCheck{
        "H2_POL3_RenewableMismatch",
        "POL_3 lowers energy_cost_unit >= 5% and raises unmet_demand_unit >= 3%",
        pct_a2 <= -5.0 && pct_b2 >= 3.0 && std::abs(ta2) >= 3.0 && std::abs(tb2) >= 3.0,
        pct_a2, pct_b2, ta2, tb2, da2, db2, vac2
    });

    // H3_POL5_TariffEquity: On D1, POL_5 lowers peak_demand_unit >= 5% and raises equity_gap_ratio >= 3%
    std::vector<double> d1_p0_pk, d1_p5_pk, d1_p0_eq, d1_p5_eq;
    for (const auto& r : rows) {
        if (r.disruption == 1 && r.policy == 0) {
            d1_p0_pk.push_back(r.peak_demand_unit);
            d1_p0_eq.push_back(r.equity_gap_ratio);
        } else if (r.disruption == 1 && r.policy == 5) {
            d1_p5_pk.push_back(r.peak_demand_unit);
            d1_p5_eq.push_back(r.equity_gap_ratio);
        }
    }
    double m3a0 = mean_std(d1_p0_pk).first, m3a5 = mean_std(d1_p5_pk).first;
    double m3b0 = mean_std(d1_p0_eq).first, m3b5 = mean_std(d1_p5_eq).first;
    double ta3, da3, tb3, db3;
    paired_stats(d1_p0_pk, d1_p5_pk, mda, sea, ta3, da3);
    paired_stats(d1_p0_eq, d1_p5_eq, mdb, seb, tb3, db3);
    double pct_a3 = m3a0 > 1e-9 ? (m3a5 - m3a0) / m3a0 * 100.0 : 0.0;
    double pct_b3 = m3b0 > 1e-9 ? (m3b5 - m3b0) / m3b0 * 100.0 : 0.0;
    bool vac3 = std::abs(ta3) > 1e3 || std::abs(da3) > 50.0 || std::abs(tb3) > 1e3 || std::abs(db3) > 50.0;
    if (vac3) {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "H3_POL5_TariffEquity: ta=%.2f tb=%.2f", ta3, tb3);
        out_vacuous.emplace_back(buf);
    }
    out_hyps.push_back(HypothesisCheck{
        "H3_POL5_TariffEquity",
        "On D1, POL_5 lowers peak_demand_unit >= 5% and raises equity_gap_ratio >= 3%",
        pct_a3 <= -5.0 && pct_b3 >= 3.0 && std::abs(ta3) >= 3.0 && std::abs(tb3) >= 3.0,
        pct_a3, pct_b3, ta3, tb3, da3, db3, vac3
    });

    // Interaction POL_1 x POL_2 on unmet_demand_unit (via POL_8)
    double s0 = 0, s1 = 0, s2 = 0, s8 = 0;
    std::size_t n0 = 0, n1 = 0, n2 = 0, n8 = 0;
    for (const auto& r : rows) {
        if (r.policy == 0) { s0 += r.unmet_demand_unit; ++n0; }
        else if (r.policy == 1) { s1 += r.unmet_demand_unit; ++n1; }
        else if (r.policy == 2) { s2 += r.unmet_demand_unit; ++n2; }
        else if (r.policy == 8) { s8 += r.unmet_demand_unit; ++n8; }
    }
    const double m0 = s0 / std::max<std::size_t>(1, n0);
    const double e1 = (s1 / std::max<std::size_t>(1, n1)) - m0;
    const double e2 = (s2 / std::max<std::size_t>(1, n2)) - m0;
    const double e8 = (s8 / std::max<std::size_t>(1, n8)) - m0;
    out_inter = InteractionCheck{
        "POL_1_x_POL_2_BufferSubstitutability",
        e1, e2, e8, e1 + e2, e8 - (e1 + e2)
    };
}

} // namespace clepsydra
