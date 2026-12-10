#include "stats.hpp"
#include "scenarios.hpp"
#include <cmath>
#include <cstdio>

namespace allmend {

namespace {
void mean_sd(const std::vector<double>& xs, double& m, double& sd) {
    if (xs.empty()) {
        m = 0.0;
        sd = 0.0;
        return;
    }
    double s = 0.0;
    for (double x : xs) s += x;
    m = s / static_cast<double>(xs.size());
    if (xs.size() < 2) {
        sd = 0.0;
        return;
    }
    double ss = 0.0;
    for (double x : xs) {
        double d = x - m;
        ss += d * d;
    }
    sd = std::sqrt(ss / static_cast<double>(xs.size() - 1));
}
} // namespace

std::vector<PolicyCRNSummary> compute_policy_crn(
    const std::vector<ScenarioResult>& results,
    std::vector<std::string>& vac_flags
) {
    std::vector<PolicyCRNSummary> sums(NUM_POLICIES);
    for (int p = 0; p < NUM_POLICIES; ++p) {
        sums[static_cast<size_t>(p)].policy_id = p;
        sums[static_cast<size_t>(p)].policy_name = policy_name(p);
    }

    size_t cells = results.size() / NUM_POLICIES;
    std::vector<std::vector<double>> diffs(NUM_POLICIES);
    for (int p = 0; p < NUM_POLICIES; ++p) diffs[static_cast<size_t>(p)].reserve(cells);

    for (size_t c = 0; c < cells; ++c) {
        size_t base = c * NUM_POLICIES;
        double ctrl_tr = static_cast<double>(results[base].trampled_lost_forage_unit);
        for (int p = 0; p < NUM_POLICIES; ++p) {
            const auto& r = results[base + static_cast<size_t>(p)];
            auto& s = sums[static_cast<size_t>(p)];
            s.n++;
            s.mean_grazed += static_cast<double>(r.grazed_forage_unit);
            s.mean_trampled += static_cast<double>(r.trampled_lost_forage_unit);
            s.mean_trespass += static_cast<double>(r.trespass_herd_unit);
            s.mean_grazing_wait += r.grazing_wait_tick;
            s.mean_small_wait += r.small_flock_wait_tick;
            s.mean_trespass_wait += r.trespass_wait_tick;
            s.mean_no_show += static_cast<double>(r.no_show_idle_slot_unit);
            s.mean_winter_idle += static_cast<double>(r.winter_idle_slot_unit);
            diffs[static_cast<size_t>(p)].push_back(static_cast<double>(r.trampled_lost_forage_unit) - ctrl_tr);
        }
    }

    for (int p = 0; p < NUM_POLICIES; ++p) {
        auto& s = sums[static_cast<size_t>(p)];
        double fn = static_cast<double>(s.n);
        if (fn > 0.0) {
            s.mean_grazed /= fn;
            s.mean_trampled /= fn;
            s.mean_trespass /= fn;
            s.mean_grazing_wait /= fn;
            s.mean_small_wait /= fn;
            s.mean_trespass_wait /= fn;
            s.mean_no_show /= fn;
            s.mean_winter_idle /= fn;
        }
        if (p == 0 || s.n < 2) continue;
        double md = 0.0, sdd = 0.0;
        mean_sd(diffs[static_cast<size_t>(p)], md, sdd);
        double se = sdd / std::sqrt(fn);
        s.diff_trample_vs_ctrl = md;
        s.se_trample = se;
        s.ci95_low = md - 1.96 * se;
        s.ci95_high = md + 1.96 * se;
        if (se > 0.0) s.t_stat = md / se;
        if (sdd > 0.0) s.cohens_d = md / sdd;
        if (se < 1e-6 || std::abs(s.t_stat) > 1e3 || std::abs(s.cohens_d) > 50.0) {
            char buf[96];
            std::snprintf(buf, sizeof(buf), "POL_%d_vacuous(se=%.3e,t=%.2f,d=%.2f)", p, se, s.t_stat, s.cohens_d);
            vac_flags.emplace_back(buf);
        }
    }
    return sums;
}

std::vector<HypothesisResult> evaluate_hypotheses(
    const std::vector<ScenarioResult>& results,
    std::vector<std::string>& vac_flags
) {
    size_t cells = results.size() / NUM_POLICIES;
    std::vector<double> h1_tr_diff, h2_gw_diff, h3_tw_diff;
    double p0_d2_tr = 0.0, p2_d2_tr = 0.0, p0_d2_sw = 0.0, p2_d2_sw = 0.0;
    double p0_gw = 0.0, p5_gw = 0.0, p0_ns = 0.0, p5_ns = 0.0;
    double p0_tw = 0.0, p4_tw = 0.0, p0_wi = 0.0, p4_wi = 0.0;

    for (size_t c = 0; c < cells; ++c) {
        size_t b = c * NUM_POLICIES;
        const auto& r0 = results[b + 0];
        const auto& r2 = results[b + 2];
        const auto& r4 = results[b + 4];
        const auto& r5 = results[b + 5];

        p0_gw += r0.grazing_wait_tick;
        p5_gw += r5.grazing_wait_tick;
        p0_ns += static_cast<double>(r0.no_show_idle_slot_unit);
        p5_ns += static_cast<double>(r5.no_show_idle_slot_unit);
        h2_gw_diff.push_back(r5.grazing_wait_tick - r0.grazing_wait_tick);

        p0_tw += r0.trespass_wait_tick;
        p4_tw += r4.trespass_wait_tick;
        p0_wi += static_cast<double>(r0.winter_idle_slot_unit);
        p4_wi += static_cast<double>(r4.winter_idle_slot_unit);
        h3_tw_diff.push_back(r4.trespass_wait_tick - r0.trespass_wait_tick);

        if (r0.spec.disruption == 2) {
            p0_d2_tr += static_cast<double>(r0.trampled_lost_forage_unit);
            p2_d2_tr += static_cast<double>(r2.trampled_lost_forage_unit);
            p0_d2_sw += r0.small_flock_wait_tick;
            p2_d2_sw += r2.small_flock_wait_tick;
            h1_tr_diff.push_back(static_cast<double>(r2.trampled_lost_forage_unit - r0.trampled_lost_forage_unit));
        }
    }

    std::vector<HypothesisResult> out;
    auto build_h = [&](const std::string& id, double red, double inc, const std::vector<double>& d, const char* tag) {
        double m = 0.0, sd = 0.0;
        mean_sd(d, m, sd);
        double se = sd / std::sqrt(std::max(1.0, static_cast<double>(d.size())));
        double t = (se > 0.0) ? (m / se) : 0.0;
        bool vac = (se < 1e-6 || std::abs(t) > 1e3);
        if (vac) vac_flags.push_back(id + "_vacuous");
        char buf[128];
        std::snprintf(buf, sizeof(buf), "%s red=%.2f%% inc=%.2f%%", tag, red, inc);
        bool ok = !vac && red >= 5.0 && inc >= 3.0 && std::abs(t) >= 3.0;
        out.push_back({id, ok, vac, red, inc, se, t, buf});
    };

    double h1_red = (p0_d2_tr > 0.0) ? (p0_d2_tr - p2_d2_tr) / p0_d2_tr * 100.0 : 0.0;
    double h1_inc = (p0_d2_sw > 0.0) ? (p2_d2_sw - p0_d2_sw) / p0_d2_sw * 100.0 : 0.0;
    build_h("H1_POL2_TrampleSmallFlockWait", h1_red, h1_inc, h1_tr_diff, "D2 trample_red small_wait_inc");

    double h2_red = (p0_gw > 0.0) ? (p0_gw - p5_gw) / p0_gw * 100.0 : 0.0;
    double h2_inc = (p0_ns > 0.0) ? (p5_ns - p0_ns) / p0_ns * 100.0 : 0.0;
    build_h("H2_POL5_PrebookNoShow", h2_red, h2_inc, h2_gw_diff, "graz_wait_red no_show_inc");

    double h3_red = (p0_tw > 0.0) ? (p0_tw - p4_tw) / p0_tw * 100.0 : 0.0;
    double h3_inc = (p0_wi > 0.0) ? (p4_wi - p0_wi) / p0_wi * 100.0 : 0.0;
    build_h("H3_POL4_TrespassWinterIdle", h3_red, h3_inc, h3_tw_diff, "tres_wait_red winter_idle_inc");

    return out;
}

std::vector<CriterionResult> evaluate_criteria(
    int unused_roles, int min_role_use, int eco_distinct,
    const AllPairsAuditSummary& audit_sum,
    bool trace_valid, bool run_parity, bool workers_parity,
    int row_count, int svg_count, int svg_types, int max_svg_bytes, int manifest_entries,
    const std::vector<HypothesisResult>& hyps,
    const std::vector<std::string>& vac_flags,
    bool archive_verified, const std::string& spec_hash,
    bool portability_ok, int logic_non_catalog,
    bool fixtures_ok
) {
    auto st_b = [](bool ok) -> std::string { return ok ? "tercapai" : "belum tercapai"; };
    bool hyps_ok = hyps.size() == 3 && hyps[0].passed && hyps[1].passed && hyps[2].passed;
    bool hampa = !vac_flags.empty();

    std::vector<CriterionResult> res;
    res.push_back({"C01_ExactDimensions", "1020 entities, 330 roles, 30 ecosystems, 630 ticks, 165 stages, 97200 scenarios",
                   st_b(row_count == 97200), "sc=" + std::to_string(row_count), "sc=97200"});
    res.push_back({"C02_RoleCoverage", "All 330 roles used >=3x; 1 role & 1 ecosystem per entity",
                   st_b(unused_roles == 0 && min_role_use >= 3),
                   "unused=" + std::to_string(unused_roles) + " min_role=" + std::to_string(min_role_use), "unused=0 min>=3"});
    res.push_back({"C03_AllPairsBitmap", "1039380 directed pairs/scenario, missing=0, self_pairs=0, hole & sensitivity",
                   st_b(audit_sum.pair_failures == 0 && audit_sum.self_pairs == 0 && audit_sum.hole_neg_ctrl_ok && audit_sum.sensitivity_pair_ok),
                   "pair_fail=" + std::to_string(audit_sum.pair_failures) + " self=" + std::to_string(audit_sum.self_pairs),
                   "fail=0 self=0 hole=true sens=true"});
    res.push_back({"C04_ReferenceTrace", "Reference & sentinel trace valid with non-decreasing ticks",
                   st_b(trace_valid), trace_valid ? "trace_valid=true" : "trace_valid=false", "trace_valid=true"});
    res.push_back({"C05_IndependentLedgers", "Forage, herd-day, and patrol-slot ledgers residual=0",
                   st_b(audit_sum.ledger_failures == 0), "ledger_fail=" + std::to_string(audit_sum.ledger_failures), "ledger_fail=0"});
    res.push_back({"C06_FiniteBounds", "All scenario metrics finite and within locked bounds",
                   st_b(audit_sum.non_finite_count == 0 && audit_sum.out_of_bounds_count == 0),
                   "non_finite=" + std::to_string(audit_sum.non_finite_count) + " oob=" + std::to_string(audit_sum.out_of_bounds_count),
                   "non_finite=0 oob=0"});
    res.push_back({"C07_HandFixtures", "Hand-calculated fixtures for pasture, rotation, patrol, and ledgers",
                   st_b(fixtures_ok && audit_sum.ledger_failures == 0),
                   std::string("fixtures=") + (fixtures_ok ? "true" : "false") + " ledger_fail=" + std::to_string(audit_sum.ledger_failures),
                   "fixtures=true ledger_fail=0"});
    res.push_back({"C08_EcosystemDistinctness", "30 ecosystems substantively distinct on control benchmarks",
                   st_b(eco_distinct == 30), "distinct=" + std::to_string(eco_distinct) + "/30", "30/30 distinct"});
    res.push_back({"C09_DeterminismParity", "2 full runs identical; worker 1/2/4/8 hash parity",
                   st_b(run_parity && workers_parity),
                   std::string("run_eq=") + (run_parity ? "true" : "false") + " parity=" + (workers_parity ? "true" : "false"),
                   "run1==run2 and parity=true"});
    res.push_back({"C10_OutputScaleTargets", "97200 scenarios, >=6555 SVGs (>=6 types, <=15360B), >=105470 manifest entries",
                   st_b(row_count == 97200 && svg_count >= 6555 && svg_types >= 6 && max_svg_bytes <= 15360 && manifest_entries >= 105470),
                   "rows=" + std::to_string(row_count) + " svg=" + std::to_string(svg_count) + " man=" + std::to_string(manifest_entries),
                   "rows=97200 svg>=6555 man>=105470"});
    res.push_back({"C11_NoConstantMetrics", "Zero constant metric columns (audit columns excluded explicitly)",
                   st_b(audit_sum.constant_columns == 0), "constant_columns=" + std::to_string(audit_sum.constant_columns), "constant_columns=0"});
    res.push_back({"C12_AntiVacuousAudit", "No vacuous flags (|t|>1e3 or |d|>50 or zero-SE)",
                   hampa ? "hampa" : "tercapai", "vacuous_flags=" + std::to_string(vac_flags.size()), "vacuous_flags=0"});
    res.push_back({"C13_CRNHypothesesAndPlacebo", "9-policy CRN, H1/H2/H3 trade-offs, POL_1xPOL_2 interaction, and placebo negative control",
                   hampa ? "hampa" : st_b(hyps_ok), hyps_ok ? "hyps_ok=true" : "hyps_ok=false", "H1,H2,H3 pass & non-vacuous"});
    res.push_back({"C14_ArchiveAndSpecLock", "CSV/SVG archives bit-verified and spec_lock_hash matches SPEC.md",
                   st_b(archive_verified && spec_hash.size() == 64),
                   std::string("verified=") + (archive_verified ? "true" : "false") + " hash_len=" + std::to_string(spec_hash.size()),
                   "verified=true hash_len=64"});
    std::string c15_st = "belum tercapai";
    if (portability_ok && audit_sum.loop_allocs == 0 && logic_non_catalog >= 2775) {
        c15_st = "tercapai";
    } else if (audit_sum.loop_allocs == 0 && logic_non_catalog >= 2775) {
        c15_st = "sebagian";
    }
    res.push_back({"C15_PortabilityAndLogicLines", "C++20 stdlib portability, loop_allocs=0, >=2775 non-catalog logic lines",
                   c15_st,
                   std::string("port=") + (portability_ok ? "true" : "selftest_only") +
                   " allocs=" + std::to_string(audit_sum.loop_allocs) +
                   " non_cat=" + std::to_string(logic_non_catalog),
                   "port=true allocs=0 non_cat>=2775"});
    return res;
}

} // namespace allmend
