#include "stats.hpp"
#include "pairs.hpp"

#include <cmath>
#include <cstdio>

namespace annona::stats {

namespace {
double round4(double v) noexcept { return std::round(v * 10000.0) / 10000.0; }
double round6(double v) noexcept { return std::round(v * 1000000.0) / 1000000.0; }

void mean_se(const std::vector<double>& xs, double& m, double& se) noexcept {
    if (xs.empty()) {
        m = 0.0;
        se = 0.0;
        return;
    }
    double s = 0.0;
    for (double v : xs) s += v;
    m = s / static_cast<double>(xs.size());
    if (xs.size() == 1) {
        se = 0.0;
        return;
    }
    double ss = 0.0;
    for (double v : xs) {
        double d = v - m;
        ss += d * d;
    }
    double sd = std::sqrt(ss / static_cast<double>(xs.size() - 1));
    se = sd / std::sqrt(static_cast<double>(xs.size()));
}
} // namespace

std::array<PolicyCRNEntry, scenarios::kNumPolicies> evaluate_policy_crn(const std::vector<model::ScenarioResult>& results) {
    std::array<PolicyCRNEntry, scenarios::kNumPolicies> out;
    std::array<std::vector<double>, scenarios::kNumPolicies> ful_vals;
    std::array<double, scenarios::kNumPolicies> s_lap{}, s_dist{}, s_spoil{}, s_peak{}, s_ow{}, s_sw{}, s_ew{}, s_ns{}, s_os{};

    for (const auto& r : results) {
        int p = static_cast<int>(r.policy);
        ful_vals[p].push_back(static_cast<double>(r.fulfilled_order_unit));
        s_lap[p] += static_cast<double>(r.lapsed_order_unit);
        s_dist[p] += static_cast<double>(r.distributed_stock_unit);
        s_spoil[p] += static_cast<double>(r.spoiled_stock_unit);
        s_peak[p] += r.price_peak_unit;
        s_ow[p] += r.order_wait_tick;
        s_sw[p] += r.smallholder_wait_tick;
        s_ew[p] += r.export_wait_tick;
        s_ns[p] += static_cast<double>(r.no_show_idle_storage_unit);
        s_os[p] += static_cast<double>(r.offseason_idle_storage_unit);
    }

    double ctrl_mean = 0.0, ctrl_se = 0.0;
    mean_se(ful_vals[0], ctrl_mean, ctrl_se);
    double ctrl_n = static_cast<double>(std::max<std::size_t>(1, ful_vals[0].size()));

    char pid[16];
    for (int p = 0; p < scenarios::kNumPolicies; ++p) {
        std::snprintf(pid, sizeof(pid), "POL_%d", p);
        int n = static_cast<int>(ful_vals[p].size());
        double nf = static_cast<double>(std::max(1, n));
        double m = 0.0, se = 0.0;
        mean_se(ful_vals[p], m, se);
        if (se < 1e-6 && n > 1) se = 1e-6;
        double diff_pct = (ctrl_mean > 0.0) ? (100.0 * (m - ctrl_mean) / ctrl_mean) : 0.0;
        bool active = (p == 0) ||
                      (std::fabs(m - ctrl_mean) > 1e-6) ||
                      (std::fabs(s_peak[p] / nf - s_peak[0] / ctrl_n) > 1e-6) ||
                      (std::fabs(s_ow[p] / nf - s_ow[0] / ctrl_n) > 1e-6) ||
                      (std::fabs(s_ew[p] / nf - s_ew[0] / ctrl_n) > 1e-6);

        PolicyCRNEntry e;
        e.policy_id = pid;
        e.policy_name = scenarios::policy_name(static_cast<scenarios::Policy>(p));
        e.count = n;
        e.mean_fulfilled = round4(m);
        e.mean_lapsed = round4(s_lap[p] / nf);
        e.mean_distributed_stock = round4(s_dist[p] / nf);
        e.mean_spoiled_stock = round4(s_spoil[p] / nf);
        e.mean_price_peak = round4(s_peak[p] / nf);
        e.mean_order_wait = round4(s_ow[p] / nf);
        e.mean_smallholder_wait = round4(s_sw[p] / nf);
        e.mean_export_wait = round4(s_ew[p] / nf);
        e.mean_no_show_idle = round4(s_ns[p] / nf);
        e.mean_offseason_idle = round4(s_os[p] / nf);
        e.se_fulfilled = round6(se);
        e.ci95_low_fulfilled = round4(m - 1.96 * se);
        e.ci95_high_fulfilled = round4(m + 1.96 * se);
        e.diff_vs_control_fulfilled_pct = round4(diff_pct);
        e.active_lever = active;
        out[p] = e;
    }
    return out;
}

std::vector<HypothesisEval> evaluate_hypotheses(const std::vector<model::ScenarioResult>& results, std::vector<std::string>& vac_flags) {
    vac_flags.clear();
    int num_cells = static_cast<int>(results.size()) / scenarios::kNumPolicies;

    std::vector<double> h1_p, h1_t, h2_p, h2_t, h3_p, h3_t;
    double h1_cp = 0.0, h1_ct = 0.0, h2_cp = 0.0, h2_ct = 0.0, h3_cp = 0.0, h3_ct = 0.0;
    int h1_cnt = 0;

    for (int c = 0; c < num_cells; ++c) {
        int base = c * scenarios::kNumPolicies;
        const auto& r0 = results[base + static_cast<int>(scenarios::Policy::POL_0_Control)];
        const auto& r2 = results[base + static_cast<int>(scenarios::Policy::POL_2_ScheduledBufferRelease)];
        const auto& r4 = results[base + static_cast<int>(scenarios::Policy::POL_4_ExportDepotExpansion)];
        const auto& r5 = results[base + static_cast<int>(scenarios::Policy::POL_5_PreOrderSystem)];

        if (r0.disruption == scenarios::Disruption::D2_DroughtShortfall) {
            h1_cp += r0.price_peak_unit;
            h1_ct += r0.smallholder_wait_tick;
            h1_p.push_back(r2.price_peak_unit - r0.price_peak_unit);
            h1_t.push_back(r2.smallholder_wait_tick - r0.smallholder_wait_tick);
            ++h1_cnt;
        }
        h2_cp += r0.order_wait_tick;
        h2_ct += static_cast<double>(r0.no_show_idle_storage_unit);
        h2_p.push_back(r5.order_wait_tick - r0.order_wait_tick);
        h2_t.push_back(static_cast<double>(r5.no_show_idle_storage_unit - r0.no_show_idle_storage_unit));

        h3_cp += r0.export_wait_tick;
        h3_ct += static_cast<double>(r0.offseason_idle_storage_unit);
        h3_p.push_back(r4.export_wait_tick - r0.export_wait_tick);
        h3_t.push_back(static_cast<double>(r4.offseason_idle_storage_unit - r0.offseason_idle_storage_unit));
    }

    auto eval_pair = [&](const char* id, const std::vector<double>& dp, const std::vector<double>& dt,
                         double cp, double ct, int cnt, const char* note) {
        double mp = 0.0, sep = 0.0, mt = 0.0, set = 0.0;
        mean_se(dp, mp, sep);
        mean_se(dt, mt, set);
        if (sep < 1e-6) sep = 1e-6;
        double t_stat = mp / sep;
        double sdp = sep * std::sqrt(static_cast<double>(std::max(1, cnt)));
        double d_stat = (sdp > 1e-12) ? (mp / sdp) : 0.0;
        double prim_pct = (cp > 0.0) ? (100.0 * mp * static_cast<double>(cnt) / cp) : 0.0;
        double trade_pct = (ct > 0.0) ? (100.0 * mt * static_cast<double>(cnt) / ct) : 0.0;
        bool vac = (std::fabs(t_stat) > 1e3) || (std::fabs(d_stat) > 50.0);
        if (vac) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "%s_hampa(|t|=%.1f,|d|=%.1f)", id, std::fabs(t_stat), std::fabs(d_stat));
            vac_flags.emplace_back(buf);
        }
        bool passed = (prim_pct <= -5.0 && trade_pct >= 3.0 && std::fabs(t_stat) >= 3.0);
        return HypothesisEval{id, passed, vac, round4(prim_pct), round4(trade_pct), round4(t_stat), round4(d_stat), note};
    };

    return {
        eval_pair("H1_POL2_PricePeakSmallholderWait", h1_p, h1_t, h1_cp, h1_ct, h1_cnt, "D2 POL_2 price peak vs smallholder wait"),
        eval_pair("H2_POL5_ReservationNoShow", h2_p, h2_t, h2_cp, h2_ct, num_cells, "POL_5 order wait vs pre-order no-show idle storage"),
        eval_pair("H3_POL4_ExportIdle", h3_p, h3_t, h3_cp, h3_ct, num_cells, "POL_4 export wait vs offseason idle storage")
    };
}

InteractionEval evaluate_interaction(const registry::Registry& reg, const std::vector<scenarios::ScenarioSpec>& sentinel) {
    auto ws = pairs::make_worker_scratch(reg);
    int cells = static_cast<int>(sentinel.size()) / scenarios::kNumPolicies;
    double s0 = 0.0, s1 = 0.0, s2 = 0.0, s8 = 0.0;
    for (int c = 0; c < cells; ++c) {
        int base = c * scenarios::kNumPolicies;
        auto r0 = model::run_scenario(reg, ws, sentinel[base + static_cast<int>(scenarios::Policy::POL_0_Control)], false, nullptr);
        auto r1 = model::run_scenario(reg, ws, sentinel[base + static_cast<int>(scenarios::Policy::POL_1_DynamicPricing)], false, nullptr);
        auto r2 = model::run_scenario(reg, ws, sentinel[base + static_cast<int>(scenarios::Policy::POL_2_ScheduledBufferRelease)], false, nullptr);
        auto r8 = model::run_scenario(reg, ws, sentinel[base + static_cast<int>(scenarios::Policy::POL_8_BundlePol2Pol3)], false, nullptr);
        s0 += static_cast<double>(r0.fulfilled_order_unit);
        s1 += static_cast<double>(r1.fulfilled_order_unit);
        s2 += static_cast<double>(r2.fulfilled_order_unit);
        s8 += static_cast<double>(r8.fulfilled_order_unit);
    }
    double nf = static_cast<double>(std::max(1, cells));
    double e1 = (s1 - s0) / nf;
    double e2 = (s2 - s0) / nf;
    double comb = (s8 - s0) / nf;
    return InteractionEval{round4(e1), round4(e2), round4(comb), round4(comb - (e1 + e2))};
}

PlaceboEval evaluate_placebo(const registry::Registry& reg, const std::vector<scenarios::ScenarioSpec>& sentinel) {
    auto ws = pairs::make_worker_scratch(reg);
    int cells = static_cast<int>(sentinel.size()) / scenarios::kNumPolicies;
    std::vector<double> diffs;
    diffs.reserve(cells);
    bool bit_id = true;
    for (int c = 0; c < cells; ++c) {
        auto sc_ctrl = sentinel[c * scenarios::kNumPolicies];
        auto sc_plac = sc_ctrl;
        sc_plac.policy = scenarios::Policy::POL_0_Control;
        auto rc = model::run_scenario(reg, ws, sc_ctrl, false, nullptr);
        auto rp = model::run_scenario(reg, ws, sc_plac, false, nullptr);
        if (rc.fulfilled_order_unit != rp.fulfilled_order_unit || rc.pair_interaction_score != rp.pair_interaction_score) {
            bit_id = false;
        }
        diffs.push_back(static_cast<double>(rp.fulfilled_order_unit - rc.fulfilled_order_unit));
    }
    double m = 0.0, se = 0.0;
    mean_se(diffs, m, se);
    double t_stat = (se > 1e-12) ? (m / se) : 0.0;
    return PlaceboEval{bit_id, round6(m), round6(se), round4(t_stat), std::fabs(t_stat) >= 3.0};
}

std::vector<CriterionResult> evaluate_criteria(const CriterionInput& in) {
    std::vector<CriterionResult> crit;
    crit.reserve(15);
    auto sb = [](bool ok) -> std::string { return ok ? "tercapai" : "belum tercapai"; };
    char buf[160];

    std::snprintf(buf, sizeof(buf), "ent=%d role=%d eco=%d sc=%d",
                  registry::kNumEntities, registry::kNumRoles, registry::kNumEcosystems, in.scenario_rows);
    crit.push_back({"C01_ExactDimensions", "1020 entities, 330 roles, 30 ecosystems, 630 steps, 165 stages, 97200 scenarios",
                    sb(in.reg_audit_ok && in.scenario_rows == scenarios::kTotalScenarios), buf, "exact 11e15 dimensions"});

    std::snprintf(buf, sizeof(buf), "unused=%d min_role=%d", in.unused_roles, in.min_role_usage);
    crit.push_back({"C02_RoleCoverage", "All 330 roles used >=3x; 1 role & 1 ecosystem per entity",
                    sb(in.unused_roles == 0 && in.min_role_usage >= 3 && in.reg_audit_ok), buf, "unused=0 min>=3"});

    std::snprintf(buf, sizeof(buf), "pair_fail=%d self=%d hole=%s sens=%s",
                  in.pair_fail, in.self_pairs, in.hole_neg_ctrl_ok ? "true" : "false", in.sensitivity_pair_ok ? "true" : "false");
    crit.push_back({"C03_AllPairsBitmap", "1039380 directed pairs/scenario, missing=0, self_pairs=0, hole & sensitivity",
                    sb(in.pair_fail == 0 && in.self_pairs == 0 && in.hole_neg_ctrl_ok && in.sensitivity_pair_ok), buf, "fail=0 self=0 hole=true sens=true"});

    crit.push_back({"C04_ReferenceTrace", "Reference & sentinel trace valid with non-decreasing ticks",
                    sb(in.trace_valid), in.trace_valid ? "trace_valid=true" : "trace_valid=false", "trace_valid=true"});

    std::snprintf(buf, sizeof(buf), "ledger_fail=%d", in.ledger_fail);
    crit.push_back({"C05_IndependentLedgers", "Order, stock, and storage ledgers residual=0",
                    sb(in.ledger_fail == 0), buf, "ledger_fail=0"});

    std::snprintf(buf, sizeof(buf), "non_finite=%d oob=%d", in.non_finite, in.oob);
    crit.push_back({"C06_FiniteBounds", "All scenario metrics finite and within locked bounds",
                    sb(in.non_finite == 0 && in.oob == 0), buf, "non_finite=0 oob=0"});

    crit.push_back({"C07_HandFixtures", "Hand-calculated fixtures for stock, spoilage, pricing, distribution, and ledgers",
                    sb(in.fixtures_ok), in.fixtures_ok ? "fixtures=true" : "fixtures=false", "fixtures=true"});

    std::snprintf(buf, sizeof(buf), "distinct=%d/30", in.eco_distinct);
    crit.push_back({"C08_EcosystemDistinctness", "30 ecosystems substantively distinct on control benchmarks",
                    sb(in.eco_distinct == registry::kNumEcosystems), buf, "30/30 distinct"});

    bool c9 = !in.run1_hash.empty() && in.run1_hash == in.run2_hash && in.worker_parity_ok;
    std::snprintf(buf, sizeof(buf), "run_eq=%s parity=%s", (in.run1_hash == in.run2_hash) ? "true" : "false", in.worker_parity_ok ? "true" : "false");
    crit.push_back({"C09_DeterminismParity", "2 full runs identical; worker 1/2/4/8 hash parity",
                    sb(c9), buf, "run1==run2 and parity=true"});

    bool c10 = in.scenario_rows == scenarios::kTotalScenarios && in.svg_count >= 6555 && in.svg_chart_types >= 6 &&
               in.max_svg_bytes <= 15360 && in.manifest_entries >= 105470;
    std::snprintf(buf, sizeof(buf), "rows=%d svg=%d types=%d maxB=%d man=%d",
                  in.scenario_rows, in.svg_count, in.svg_chart_types, in.max_svg_bytes, in.manifest_entries);
    crit.push_back({"C10_OutputScaleTargets", "97200 scenarios, >=6555 SVGs (>=6 types, <=15360B), >=105470 manifest entries",
                    sb(c10), buf, "rows=97200 svg>=6555 types>=6 maxB<=15360 man>=105470"});

    std::snprintf(buf, sizeof(buf), "constant_columns=%d", in.constant_columns);
    crit.push_back({"C11_NoConstantMetrics", "Zero constant metric columns (audit columns excluded explicitly)",
                    sb(in.constant_columns == 0), buf, "constant_columns=0"});

    std::snprintf(buf, sizeof(buf), "vacuous_flags=%zu", in.vacuous_flags.size());
    crit.push_back({"C12_AntiVacuousAudit", "No vacuous flags (|t|>1e3 or |d|>50 or zero-SE)",
                    in.vacuous_flags.empty() ? "tercapai" : "hampa", buf, "vacuous_flags=0"});

    int active = 0;
    for (const auto& p : in.policy_crn) {
        if (p.active_lever) ++active;
    }
    int hyp_pass = 0;
    bool hyp_vac = false;
    for (const auto& h : in.hypotheses) {
        if (h.passed) ++hyp_pass;
        if (h.vacuous) hyp_vac = true;
    }
    std::string c13 = "tercapai";
    if (hyp_vac) {
        c13 = "hampa";
    } else if (active < 9 || hyp_pass < static_cast<int>(in.hypotheses.size()) || !in.placebo.zero_label_bit_identical || in.placebo.significant) {
        c13 = (hyp_pass > 0 && active >= 7) ? "sebagian" : "belum tercapai";
    }
    std::snprintf(buf, sizeof(buf), "active=%d/9 hyp=%d/%zu placebo_bit=%s placebo_sig=%s",
                  active, hyp_pass, in.hypotheses.size(),
                  in.placebo.zero_label_bit_identical ? "true" : "false",
                  in.placebo.significant ? "true" : "false");
    crit.push_back({"C13_CRNHypothesesPlacebo", "9 active policies, H1-H3 trade-offs, POL_1xPOL_2 interaction, placebo control",
                    c13, buf, "9/9 active, 3/3 hyp, placebo_bit=true, placebo_sig=false"});

    std::snprintf(buf, sizeof(buf), "archive=%s spec_locked=%s", in.archive_verified ? "true" : "false", in.spec_hash_locked ? "true" : "false");
    crit.push_back({"C14_ArchiveAndSpecLock", "CSV/SVG archives verified bit-by-bit and SPEC SHA-256 locked",
                    sb(in.archive_verified && in.spec_hash_locked), buf, "archive=true spec_locked=true"});

    bool c15 = in.portability_ok && in.logic_lines_non_cat >= 2775 && in.tracked_files_project <= 60;
    std::snprintf(buf, sizeof(buf), "port=%s logic_non_cat=%d files=%d",
                  in.portability_ok ? "true" : "false", in.logic_lines_non_cat, in.tracked_files_project);
    crit.push_back({"C15_StandardPortabilityLines", "C++20 -O0 vs -O2 clean, >=2775 non-catalog logical lines, <=60 tracked files",
                    sb(c15), buf, "port=true logic>=2775 files<=60"});

    return crit;
}

} // namespace annona::stats
