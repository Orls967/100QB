#include "stats.hpp"
#include "scenarios.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace agora {

static std::pair<double, double> MeanStd(const std::vector<double>& vals) {
    if (vals.empty()) {
        return {0.0, 0.0};
    }
    const double n = static_cast<double>(vals.size());
    double sum = 0.0;
    for (double v : vals) {
        sum += v;
    }
    const double m = sum / n;
    if (vals.size() < 2) {
        return {m, 0.0};
    }
    double sq = 0.0;
    for (double v : vals) {
        sq += (v - m) * (v - m);
    }
    return {m, std::sqrt(sq / (n - 1.0))};
}

static void PairedStats(
    const std::vector<double>& ctrl,
    const std::vector<double>& treat,
    double& out_se,
    double& out_t,
    double& out_d
) {
    const std::size_t n = std::min(ctrl.size(), treat.size());
    if (n < 2) {
        out_se = 1e-6;
        out_t = 0.0;
        out_d = 0.0;
        return;
    }
    std::vector<double> diffs(n);
    for (std::size_t i = 0; i < n; ++i) {
        diffs[i] = treat[i] - ctrl[i];
    }
    const auto [md, sd] = MeanStd(diffs);
    out_se = std::max(1e-6, sd / std::sqrt(static_cast<double>(n)));
    out_t = md / out_se;
    out_d = (sd > 1e-9) ? (md / sd) : 0.0;
}

std::size_t CountConstantColumns(const std::vector<ScenarioRow>& rows) {
    if (rows.size() < 2) {
        return 0;
    }
    using Fn = double (*)(const ScenarioRow&);
    const Fn ex[12] = {
        [](const ScenarioRow& r) { return r.purchasing_customer_unit; },
        [](const ScenarioRow& r) { return r.departed_customer_unit; },
        [](const ScenarioRow& r) { return r.allocated_stall_slot_unit; },
        [](const ScenarioRow& r) { return r.vacant_slot_tick; },
        [](const ScenarioRow& r) { return r.permit_compliance_ratio; },
        [](const ScenarioRow& r) { return r.vendor_exit_unit; },
        [](const ScenarioRow& r) { return r.fee_revenue_unit; },
        [](const ScenarioRow& r) { return r.small_vendor_exclusion_ratio; },
        [](const ScenarioRow& r) { return r.slot_utilization_ratio; },
        [](const ScenarioRow& r) { return r.setup_disruption_unit; },
        [](const ScenarioRow& r) { return r.revenue_equity_gap_ratio; },
        [](const ScenarioRow& r) { return r.median_recovery_tick; },
    };
    std::size_t const_cnt = 0;
    for (Fn f : ex) {
        const double first = f(rows[0]);
        bool all_eq = true;
        for (const auto& r : rows) {
            if (std::abs(f(r) - first) >= 1e-12) {
                all_eq = false;
                break;
            }
        }
        if (all_eq) {
            ++const_cnt;
        }
    }
    return const_cnt;
}

std::vector<PolicyCrnSummary> ComputePolicyCrn(const std::vector<ScenarioRow>& rows) {
    std::vector<double> ctrl_pur;
    for (const auto& r : rows) {
        if (r.policy == 0) {
            ctrl_pur.push_back(r.purchasing_customer_unit);
        }
    }
    std::vector<PolicyCrnSummary> out;
    out.reserve(kNumPolicies);

    for (std::size_t pid = 0; pid < kNumPolicies; ++pid) {
        std::vector<double> pur_v;
        double s_pur = 0, s_dep = 0, s_alloc = 0, s_vac = 0, s_comp = 0, s_exit = 0;
        double s_fee = 0, s_excl = 0, s_util = 0, s_dis = 0, s_eq = 0, s_rec = 0;
        for (const auto& r : rows) {
            if (r.policy != pid) {
                continue;
            }
            pur_v.push_back(r.purchasing_customer_unit);
            s_pur += r.purchasing_customer_unit;
            s_dep += r.departed_customer_unit;
            s_alloc += r.allocated_stall_slot_unit;
            s_vac += r.vacant_slot_tick;
            s_comp += r.permit_compliance_ratio;
            s_exit += r.vendor_exit_unit;
            s_fee += r.fee_revenue_unit;
            s_excl += r.small_vendor_exclusion_ratio;
            s_util += r.slot_utilization_ratio;
            s_dis += r.setup_disruption_unit;
            s_eq += r.revenue_equity_gap_ratio;
            s_rec += r.median_recovery_tick;
        }
        const std::size_t n = pur_v.size();
        const double nf = static_cast<double>(std::max<std::size_t>(1, n));
        const auto [m_pur, sd_pur] = MeanStd(pur_v);
        const double se_pur = std::max(1e-6, sd_pur / std::sqrt(nf));
        double p_se = se_pur, t_stat = 0.0, d = 0.0;
        if (pid != 0) {
            PairedStats(ctrl_pur, pur_v, p_se, t_stat, d);
        }
        const bool vac = (std::abs(t_stat) > 1e3 || std::abs(d) > 50.0);
        out.push_back(PolicyCrnSummary{
            pid,
            PolicyName(pid),
            n,
            s_pur / nf,
            s_dep / nf,
            s_alloc / nf,
            s_vac / nf,
            s_comp / nf,
            s_exit / nf,
            s_fee / nf,
            s_excl / nf,
            s_util / nf,
            s_dis / nf,
            s_eq / nf,
            s_rec / nf,
            se_pur,
            m_pur - 1.96 * se_pur,
            m_pur + 1.96 * se_pur,
            t_stat,
            d,
            vac,
        });
    }
    return out;
}

void EvaluateHypotheses(
    const std::vector<ScenarioRow>& rows,
    std::vector<HypothesisCheck>& out_hyps,
    InteractionCheck& out_inter,
    std::vector<std::string>& out_vac_flags
) {
    out_hyps.clear();
    out_vac_flags.clear();

    // H1_POL3_EnforcementExit: on D3 (disruption == 3), POL_3 raises permit_compliance_ratio >= 5% and vendor_exit_unit >= 3%
    std::vector<double> h1_a0, h1_a3, h1_b0, h1_b3;
    std::vector<double> h2_a0, h2_a4, h2_b0, h2_b4;
    std::vector<double> h3_a0, h3_a2, h3_b0, h3_b2;
    double p0_util = 0, p1_util = 0, p2_util = 0;
    std::size_t n0 = 0, n1 = 0, n2 = 0;

    for (const auto& r : rows) {
        if (r.disruption == 3) {
            if (r.policy == 0) {
                h1_a0.push_back(r.permit_compliance_ratio);
                h1_b0.push_back(r.vendor_exit_unit);
            } else if (r.policy == 3) {
                h1_a3.push_back(r.permit_compliance_ratio);
                h1_b3.push_back(r.vendor_exit_unit);
            }
        }
        if (r.policy == 0) {
            h2_a0.push_back(r.fee_revenue_unit);
            h2_b0.push_back(r.small_vendor_exclusion_ratio);
            h3_a0.push_back(r.slot_utilization_ratio);
            h3_b0.push_back(r.setup_disruption_unit);
            p0_util += r.slot_utilization_ratio;
            ++n0;
        } else if (r.policy == 4) {
            h2_a4.push_back(r.fee_revenue_unit);
            h2_b4.push_back(r.small_vendor_exclusion_ratio);
        } else if (r.policy == 2) {
            h3_a2.push_back(r.slot_utilization_ratio);
            h3_b2.push_back(r.setup_disruption_unit);
            p2_util += r.slot_utilization_ratio;
            ++n2;
        } else if (r.policy == 1) {
            p1_util += r.slot_utilization_ratio;
            ++n1;
        }
    }

    auto build_hyp = [&](const char* id, const char* desc,
                         const std::vector<double>& a0, const std::vector<double>& a1,
                         const std::vector<double>& b0, const std::vector<double>& b1,
                         double min_a_pct, double min_b_pct) {
        const double ma0 = MeanStd(a0).first;
        const double ma1 = MeanStd(a1).first;
        const double mb0 = MeanStd(b0).first;
        const double mb1 = MeanStd(b1).first;
        double sea = 0, ta = 0, da = 0, seb = 0, tb = 0, db = 0;
        PairedStats(a0, a1, sea, ta, da);
        PairedStats(b0, b1, seb, tb, db);
        const double pa = (ma0 > 1e-9) ? (ma1 - ma0) / ma0 * 100.0 : 0.0;
        const double pb = (mb0 > 1e-9) ? (mb1 - mb0) / mb0 * 100.0 : 0.0;
        const bool vac = (std::abs(ta) > 1e3 || std::abs(da) > 50.0 || std::abs(tb) > 1e3 || std::abs(db) > 50.0);
        if (vac) {
            char vbuf[128];
            std::snprintf(vbuf, sizeof(vbuf), "%s: ta=%.2f tb=%.2f", id, ta, tb);
            out_vac_flags.emplace_back(vbuf);
        }
        const bool passed = (!vac && pa >= min_a_pct && pb >= min_b_pct && std::abs(ta) >= 3.0 && std::abs(tb) >= 3.0);
        out_hyps.push_back(HypothesisCheck{id, desc, passed, pa, pb, ta, tb, da, db, vac});
    };

    build_hyp(
        "H1_POL3_EnforcementExit",
        "On D3, POL_3 raises permit_compliance_ratio >= 5% and vendor_exit_unit >= 3%",
        h1_a0, h1_a3, h1_b0, h1_b3, 5.0, 3.0
    );
    build_hyp(
        "H2_POL4_PricingExclusion",
        "POL_4 raises fee_revenue_unit >= 5% and small_vendor_exclusion_ratio >= 3%",
        h2_a0, h2_a4, h2_b0, h2_b4, 5.0, 3.0
    );
    build_hyp(
        "H3_POL2_RotationFriction",
        "POL_2 raises slot_utilization_ratio >= 5% and setup_disruption_unit >= 3%",
        h3_a0, h3_a2, h3_b0, h3_b2, 5.0, 3.0
    );

    const double m0 = p0_util / static_cast<double>(std::max<std::size_t>(1, n0));
    const double e1 = (p1_util / static_cast<double>(std::max<std::size_t>(1, n1))) - m0;
    const double e2 = (p2_util / static_cast<double>(std::max<std::size_t>(1, n2))) - m0;
    const double exp_add = e1 + e2;
    const double ratio = (std::abs(exp_add) > 1e-9) ? (e1 / exp_add) : 0.0;
    out_inter = InteractionCheck{
        "POL_1_x_POL_2_LotteryRotationSlotInteraction",
        e1,
        e2,
        exp_add,
        ratio,
    };
}

} // namespace agora
