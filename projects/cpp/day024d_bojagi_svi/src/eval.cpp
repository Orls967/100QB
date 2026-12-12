#include "eval.hpp"
#include "black.hpp"
#include "rng.hpp"
#include "special.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <thread>

namespace bojagi {

namespace {

std::string fmt_sci(double v, int prec = 3) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*e", prec, v);
    return std::string(buf);
}

std::string fmt_fix(double v, int prec = 4) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", prec, v);
    return std::string(buf);
}

}  // namespace

double z_crit_a() noexcept {
    return inv_norm_cdf(1.0 - 0.01 / (2.0 * static_cast<double>(kAnchorStochasticTests)));
}

std::string evaluate_criterion(
    const std::string& id,
    double measured,
    double threshold,
    const std::string& op,
    double se_val,
    double t_stat,
    double cohen_d,
    bool check_vacuous,
    std::vector<VacuousFlag>& flags) {
    if (!std::isfinite(measured)) {
        return "belum diketahui";
    }
    if (check_vacuous) {
        std::string reason;
        if (!std::isfinite(se_val) || se_val < kSEFloor) {
            reason += "se=" + fmt_sci(se_val, 3) + " < se_floor=1e-12";
        }
        if (std::isfinite(t_stat) && std::fabs(t_stat) > kMaxTStat) {
            if (!reason.empty()) reason += "; ";
            reason += "|t_stat|=" + fmt_sci(std::fabs(t_stat), 3) + " > 1e3";
        }
        if (std::isfinite(cohen_d) && std::fabs(cohen_d) > kMaxCohenD) {
            if (!reason.empty()) reason += "; ";
            reason += "|cohen_d|=" + fmt_sci(std::fabs(cohen_d), 3) + " > 50";
        }
        if (!reason.empty()) {
            flags.push_back(VacuousFlag{id, reason});
            return "hampa";
        }
    }

    bool ok = false;
    if (op == ">=") ok = (measured >= threshold);
    else if (op == "<=") ok = (measured <= threshold);
    else if (op == "==") ok = (measured == threshold);
    else return "belum diketahui";

    return ok ? "tercapai" : "belum tercapai";
}

int run_vacuous_detector_probes() {
    int passed = 0;
    std::vector<VacuousFlag> f1;
    if (evaluate_criterion("PROBE_SE", 1.0, 0.5, ">=", 0.0, 0.0, 0.0, true, f1) == "hampa" && f1.size() == 1) {
        ++passed;
    }
    std::vector<VacuousFlag> f2;
    if (evaluate_criterion("PROBE_T", 1.0, 0.5, ">=", 1e-3, 1500.0, 0.0, true, f2) == "hampa" && f2.size() == 1) {
        ++passed;
    }
    std::vector<VacuousFlag> f3;
    if (evaluate_criterion("PROBE_D", 1.0, 0.5, ">=", 1e-3, 10.0, 75.0, true, f3) == "hampa" && f3.size() == 1) {
        ++passed;
    }
    return passed;
}

void fixed_prng_vectors(uint64_t seed, uint64_t& sm0, uint64_t& sm1, uint64_t& xo0, uint64_t& xo1) noexcept {
    SplitMix64 sm(seed);
    sm0 = sm.next();
    sm1 = sm.next();
    Xoshiro256PP xo(seed);
    xo0 = xo.next();
    xo1 = xo.next();
}

EvalBundle build_evaluation(
    const FullRunBundle& bundle,
    uint64_t seed,
    int workers,
    RunAudit& audit) {
    if (workers < 1) workers = 1;
    EvalBundle ev;
    const auto t_anch0 = std::chrono::steady_clock::now();
    const double z_crit = z_crit_a();

    auto add_anchor = [&](const std::string& id, double anchor_val, double est, double tol, const std::string& method) {
        const double abs_err = std::fabs(est - anchor_val);
        std::vector<VacuousFlag> tmp_flags;
        const std::string st = evaluate_criterion(id, abs_err, tol, "<=", 1.0, 0.0, 0.0, false, tmp_flags);
        ev.anchors.push_back(AnchorResult{id, "anchor", anchor_val, est, abs_err, tol, method, st});
    };

    // A1: wing limits on all Layer A series.
    add_anchor("A1", 0.0, bundle.layer_a.max_a1_wing_err, 1e-9, "analytic");

    // A2: minimum total variance w(k*) == w_min and w_min_grid >= w_min - 1e-14.
    const double a2_err = std::max(bundle.layer_a.max_a2_wstar_err, bundle.layer_a.max_a2_wgrid_deficit);
    add_anchor("A2", 0.0, a2_err, 1e-14, "exact");

    // A3: complex-step derivatives w', w'' on all sampled series x 4,000 strikes.
    const double a3_err = run_anchor_a3_complex_step(bundle.layer_a.sample_rows, workers, ev.a3_eval_count);
    add_anchor("A3", 0.0, a3_err, 1e-12, "independent_method");

    // A4: SSVI -> raw SVI mapping across all Layer B slices x 4,000 strikes.
    add_anchor("A4", 0.0, bundle.layer_b.max_a4_map_err, 1e-13, "exact");

    // A5: Density mass Simpson_u vs D(k_0) - D(k_3999) across all Layer B slices.
    add_anchor("A5", 0.0, bundle.layer_b.max_a5_mass_err, 1e-10, "independent_method");

    // A6: MC density repricing on S12 (full: 12 slices x 10^6 samples = 120 z-tests; small: 2 slices x 40k).
    const std::vector<SSVISliceSpec> a6_slices = audit.full_mode
        ? bundle.s12
        : std::vector<SSVISliceSpec>{bundle.s12.front(), bundle.s12.back()};
    const int a6_samples = audit.full_mode ? 1000000 : 40000;
    const int a6_nodes = audit.full_mode ? 32768 : 4096;
    const A6RepriceResult a6 = run_anchor_a6(a6_slices, seed, a6_samples, a6_nodes, workers);
    ev.a6_tests_count = a6.tests_count;
    ev.a6_min_se = a6.min_se;
    ev.a6_cdf_monotone_failures = a6.cdf_monotone_failures;
    audit.min_se_a6 = a6.min_se;
    audit.a6_cdf_monotone_failures = a6.cdf_monotone_failures;
    double a6_est = a6.max_abs_z;
    if (a6.non_finite_count > 0 || a6.cdf_monotone_failures > 0) a6_est = 999.0;
    add_anchor("A6", 0.0, a6_est, z_crit, "independent_method");

    // A7: PRNG fixed vectors + 4 z-tests (uniform mean/var, normal mean/var) + mul_no_fma check.
    uint64_t sm0 = 0, sm1 = 0, xo0 = 0, xo1 = 0;
    fixed_prng_vectors(seed, sm0, sm1, xo0, xo1);
    SplitMix64 sm_chk(seed);
    Xoshiro256PP xo_chk(seed);
    const bool vec_ok = (sm_chk.next() == sm0 && sm_chk.next() == sm1 &&
                         xo_chk.next() == xo0 && xo_chk.next() == xo1);
    constexpr int kNA7 = 200000;
    Xoshiro256PP r7(mix_stream_seed(seed, 0xA700ULL, 1ULL));
    double su = 0.0, su2 = 0.0, sn = 0.0, sn2 = 0.0;
    for (int i = 0; i < kNA7; ++i) {
        const double u = r7.uniform_open();
        su += u;
        su2 += u * u;
    }
    for (int i = 0; i < kNA7; i += 2) {
        auto [z0, z1] = r7.norm_pair();
        sn += z0 + z1;
        sn2 += z0 * z0 + z1 * z1;
    }
    const double nf7 = static_cast<double>(kNA7);
    const double mu_u = su / nf7;
    const double var_u = (su2 - nf7 * mu_u * mu_u) / (nf7 - 1.0);
    const double mu_n = sn / nf7;
    const double var_n = (sn2 - nf7 * mu_n * mu_n) / (nf7 - 1.0);
    const double z_u_m = std::fabs(mu_u - 0.5) / std::sqrt((1.0 / 12.0) / nf7);
    const double z_u_v = std::fabs(var_u - 1.0 / 12.0) / std::sqrt((1.0 / 180.0) / nf7);
    const double z_n_m = std::fabs(mu_n) / std::sqrt(1.0 / nf7);
    const double z_n_v = std::fabs(var_n - 1.0) / std::sqrt(2.0 / (nf7 - 1.0));
    double a7_est = std::max({z_u_m, z_u_v, z_n_m, z_n_v});
    const double af = 1.0 + std::ldexp(1.0, -27);
    const double bf = 1.0 - std::ldexp(1.0, -27);
    const bool fma_ok = (mul_no_fma(af, bf, -1.0) == 0.0) && (mul_no_fma(1e16, 1.0, -1e16) == 0.0);
    if (!vec_ok || !fma_ok) a7_est = 999.0;
    add_anchor("A7", 0.0, a7_est, z_crit, "exact");

    // A8: Exact noiseless raw SVI parameter recovery on S64.
    add_anchor("A8", 0.0, bundle.calib.max_a8_param_err, 1e-8, "exact");

    // A9: Order placebo (PLB_ORDER): 27 full blocks (block_id % 100 == 0) in shuffled order + mini-grid order invariance.
    int a9_mismatches = 0;
    {
        if (audit.full_mode) {
            const LayerAConfig cfg_full = build_layer_a_config(true);
            std::vector<int> sub_ids;
            for (int bid = 0; bid < kFullBlockCount; bid += 100) sub_ids.push_back(bid);
            std::vector<int> shuf = sub_ids;
            Xoshiro256PP r9(mix_stream_seed(seed, 0xA900ULL, 1ULL));
            for (std::size_t i = shuf.size() - 1; i > 0; --i) {
                const std::size_t j = static_cast<std::size_t>(r9.next() % (i + 1));
                std::swap(shuf[i], shuf[j]);
            }
            const int alt_workers = (workers >= 4) ? 2 : 1;
            const std::vector<uint64_t> shuf_digs = run_layer_a_block_subset(cfg_full, shuf, alt_workers);
            for (std::size_t i = 0; i < shuf.size(); ++i) {
                const int bid = shuf[i];
                if (shuf_digs[i] != bundle.layer_a.block_digests[static_cast<std::size_t>(bid)]) {
                    ++a9_mismatches;
                }
            }
        }
        // Also check mini-grid complete checksum invariance under shuffled block order.
        const uint64_t mini_ref = run_mini_checksum(seed, 2, nullptr);
        std::vector<int> mini_ord(15);
        for (int i = 0; i < 15; ++i) mini_ord[static_cast<std::size_t>(i)] = i;
        Xoshiro256PP r9m(mix_stream_seed(seed, 0xA901ULL, 2ULL));
        for (std::size_t i = mini_ord.size() - 1; i > 0; --i) {
            const std::size_t j = static_cast<std::size_t>(r9m.next() % (i + 1));
            std::swap(mini_ord[i], mini_ord[j]);
        }
        const uint64_t mini_shuf = run_mini_checksum(seed, 3, &mini_ord);
        if (mini_ref != mini_shuf) ++a9_mismatches;
    }
    add_anchor("A9", 0.0, static_cast<double>(a9_mismatches), 0.0, "exact");

    // A10: Normalized Black call vs independent Simpson quadrature (100,000 intervals) on 10,000 pairs (k, w) + PCP.
    const int nk_a10 = audit.full_mode ? 100 : 10;
    const int nw_a10 = audit.full_mode ? 100 : 10;
    const int simp_a10 = audit.full_mode ? 100000 : 10000;
    const int n_pairs_a10 = nk_a10 * nw_a10;
    ev.a10_pairs_count = n_pairs_a10;
    std::vector<double> max_a10_th(static_cast<std::size_t>(workers), 0.0);
    {
        std::atomic<int> next_p{0};
        std::vector<std::thread> ths;
        for (int w = 0; w < workers; ++w) {
            ths.emplace_back([&, w]() {
                double lmax = 0.0;
                while (true) {
                    const int idx = next_p.fetch_add(1, std::memory_order_relaxed);
                    if (idx >= n_pairs_a10) break;
                    const int ik = idx / nw_a10;
                    const int iw = idx % nw_a10;
                    const double kv = -2.0 + 4.0 * (static_cast<double>(ik) / static_cast<double>(nk_a10 - 1));
                    const double wv = 0.005 + 0.795 * (static_cast<double>(iw) / static_cast<double>(nw_a10 - 1));
                    const double c_an = black_call_norm(kv, wv);
                    const double p_an = black_put_norm(kv, wv);
                    const double c_qd = black_call_quad_simpson(kv, wv, simp_a10);
                    const double e_qd = std::fabs(c_an - c_qd);
                    const double e_pcp = std::fabs((c_an - p_an) - (1.0 - std::exp(kv)));
                    if (e_qd > lmax) lmax = e_qd;
                    if (e_pcp > lmax) lmax = e_pcp;
                }
                max_a10_th[static_cast<std::size_t>(w)] = lmax;
            });
        }
        for (auto& t : ths) t.join();
    }
    double a10_err = 0.0;
    for (double e : max_a10_th) {
        if (e > a10_err) a10_err = e;
    }
    add_anchor("A10", 0.0, a10_err, 1e-12, "independent_method");

    ev.anchors_elapsed_sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t_anch0).count();

    // ---------------- Hypotheses H1..H10 (no se/t_stat/cohen_d per QNT-19) ----------------
    auto add_hyp = [&](const std::string& id, const std::string& claim, const std::string& stat,
                       double measured, double threshold, const std::string& op) {
        std::vector<VacuousFlag> tmp_flags;
        const std::string st = evaluate_criterion(id, measured, threshold, op, 1.0, 0.0, 0.0, false, tmp_flags);
        ev.hypotheses.push_back(HypothesisResult{id, claim, stat, measured, threshold, st});
    };

    const auto& la = bundle.layer_a;
    const auto& lb = bundle.layer_b;
    const auto& cal = bundle.calib;
    const auto& mc = bundle.mc;

    add_hyp("H1", "Every Lee class 2 series (6,750,000) flagged det_neg_R = 1",
            "violations", static_cast<double>(la.h1_lee2_violations), 0.0, "==");

    const int64_t h2_total_miss = la.h2_miss_i + la.h2_miss_ii + la.h2_miss_iii;
    add_hyp("H2", "Butterfly detector agrees with brute-force enumeration across all 60,750,000 series",
            "misses", static_cast<double>(h2_total_miss), 0.0, "==");

    const double h3_prop = (la.h3_cols_total > 0)
        ? (static_cast<double>(la.h3_cols_pass) / static_cast<double>(la.h3_cols_total)) : 0.0;
    add_hyp("H3", "Arbitrage region upward-closed in b across 1,215,000 columns",
            "proportion", h3_prop, 0.99, ">=");

    const double h4_prop = (la.h4_rows_total > 0)
        ? (static_cast<double>(la.h4_rows_pass) / static_cast<double>(la.h4_rows_total)) : 0.0;
    add_hyp("H4", "Arbitrage region downward-closed in w_min across 1,012,500 series",
            "proportion", h4_prop, 0.99, ">=");

    add_hyp("H5", "Gatheral-Jacquier sufficiency: c1 < 4 and c2 <= 4 implies det_gmin >= -1e-12",
            "violations", static_cast<double>(lb.gj_sufficient_violations), 0.0, "==");

    add_hyp("H6", "SSVI calendar arbitrage free (gamma <= 1): w(k, theta_{i+1}) - w(k, theta_i) >= -1e-15",
            "violations", static_cast<double>(lb.calendar_violations), 0.0, "==");

    const double h7_prop = (cal.h7_total_count > 0)
        ? (static_cast<double>(cal.h7_pass_count) / static_cast<double>(cal.h7_total_count)) : 0.0;
    add_hyp("H7", "Constrained calibration ln(rmse_w) vs ln(s) slope in [0.8, 1.2] on >= 10/12 slices",
            "proportion", h7_prop, 0.83, ">=");

    const double h8_group_prop = (cal.h8_groups_total > 0)
        ? (static_cast<double>(cal.h8_groups_pass) / static_cast<double>(cal.h8_groups_total)) : 0.0;
    const double h8_eff_val = (cal.h8_lee_violations == 0) ? h8_group_prop : -1.0;
    add_hyp("H8", "Domain D enforces 0 Lee violations and det_neg_R rate <= unconstrained on >= 90% of 48 groups",
            "proportion_with_zero_lee_viol", h8_eff_val, 0.90, ">=");

    const int64_t h9_total_mis = la.h9_mirror_mismatches + la.h9_self_mirror_mismatches;
    add_hyp("H9", "PLB_MIRROR: (rho, m, k) -> (-rho, -m, -k) bit-identical enumeration digests across all 2,700 blocks",
            "mismatches", static_cast<double>(h9_total_mis), 0.0, "==");

    int h10_pass = 0;
    double mc_smin = 1e300, mc_smax = -1e300, mc_ssum = 0.0;
    for (const auto& sr : mc.slices) {
        if (sr.slope >= -0.70 && sr.slope <= -0.30) ++h10_pass;
        if (sr.slope < mc_smin) mc_smin = sr.slope;
        if (sr.slope > mc_smax) mc_smax = sr.slope;
        mc_ssum += sr.slope;
    }
    const double h10_prop = !mc.slices.empty()
        ? (static_cast<double>(h10_pass) / static_cast<double>(mc.slices.size())) : 0.0;
    const double mc_smean = !mc.slices.empty() ? (mc_ssum / static_cast<double>(mc.slices.size())) : 0.0;
    add_hyp("H10", "Monte Carlo density convergence slope in [-0.70, -0.30] on >= 10/12 slices",
            "proportion", h10_prop, 0.83, ">=");

    // ---------------- Unique section & failure conditions (QNT-06) ----------------
    auto anch_ok = [&](const std::string& id) -> bool {
        for (const auto& a : ev.anchors) {
            if (a.id == id) return a.status == "tercapai";
        }
        return false;
    };
    auto hyp_ok = [&](const std::string& id) -> bool {
        for (const auto& h : ev.hypotheses) {
            if (h.id == id) return h.status == "tercapai";
        }
        return false;
    };
    auto get_anch = [&](const std::string& id) -> const AnchorResult& {
        for (const auto& a : ev.anchors) {
            if (a.id == id) return a;
        }
        return ev.anchors[0];
    };

    UniqueSectionSummary u{};
    u.cells_layer_a = la.cells_processed;
    u.series_layer_a = la.series_processed;
    u.blocks_layer_a = la.blocks_processed;
    u.slices_layer_b = static_cast<int>(lb.slices.size());
    u.surfaces_layer_b = lb.surfaces_count;
    u.calendar_checks_b = lb.calendar_checks;
    u.calibrations_noiseless = static_cast<int>(cal.noiseless.size());
    u.calibrations_noisy = static_cast<int>(cal.noisy.size());
    u.mc_runs_layer_c = mc.total_runs;
    u.lee_class0_series = la.lee_class0_count;
    u.lee_class1_series = la.lee_class1_count;
    u.lee_class2_series = la.lee_class2_count;
    u.neg_grid_series = la.neg_grid_series_count;
    u.neg_R_series = la.neg_R_series_count;
    u.lee_safe_with_butterfly_arb = la.lee_safe_with_arb_count;
    u.arb_outside_grid_only = la.arb_outside_grid_only_count;
    u.h2_miss_i = la.h2_miss_i;
    u.h2_miss_ii = la.h2_miss_ii;
    u.h2_miss_iii = la.h2_miss_iii;
    u.ssvi_gj_sufficient_count = lb.gj_sufficient_count;
    u.ssvi_gj_sufficient_min_g = lb.gj_sufficient_min_g;
    u.ssvi_c1_ge4_count = lb.c1_ge4_count;
    u.ssvi_c1_ge4_arb_count = lb.c1_ge4_arb_count;
    u.ssvi_c2_gt4_count = lb.c2_gt4_count;
    u.ssvi_c2_gt4_arb_count = lb.c2_gt4_arb_count;
    u.ssvi_c2_gt4_c1_lt4_count = lb.c2_gt4_c1_lt4_count;
    u.ssvi_c2_gt4_c1_lt4_arb_free = lb.c2_gt4_c1_lt4_arb_free;
    u.calendar_min_margin = lb.calendar_min_margin;
    u.calib_h7_slope_min = cal.h7_slope_min;
    u.calib_h7_slope_max = cal.h7_slope_max;
    u.calib_constrained_arb = cal.constrained_arb_count;
    u.calib_unconstrained_arb = cal.unconstrained_arb_count;
    u.calib_constrained_degen = cal.constrained_degenerate_count;
    u.calib_unconstrained_degen = cal.unconstrained_degenerate_count;
    u.mc_slope_min = mc_smin;
    u.mc_slope_max = mc_smax;
    u.mc_slope_mean = mc_smean;

    u.fail_cond_a_layer_a_or_detector = !(anch_ok("A1") && anch_ok("A2") && anch_ok("A3") && anch_ok("A4") && hyp_ok("H2"));
    u.fail_cond_b_density_or_pricing = !(anch_ok("A5") && anch_ok("A6") && anch_ok("A10"));
    u.fail_cond_c_gj_calendar_mirror = !(hyp_ok("H5") && hyp_ok("H6") && hyp_ok("H9"));
    u.fail_cond_d_calib_or_mc = !(anch_ok("A8") && hyp_ok("H10"));
    u.main_claim_failed = u.fail_cond_a_layer_a_or_detector || u.fail_cond_b_density_or_pricing ||
                          u.fail_cond_c_gj_calendar_mirror || u.fail_cond_d_calib_or_mc;
    ev.unique = u;

    // ---------------- Criteria K01..K14 (single function evaluate_criterion, zero boolean literals) ----------------
    const int64_t total_nf = la.non_finite_count + lb.non_finite_count + cal.non_finite_count +
                             mc.non_finite_count + a6.non_finite_count;
    const int64_t total_bv = la.bounds_viol_count + lb.bounds_viol_count +
                             mc.cdf_monotone_failures + a6.cdf_monotone_failures;

    auto add_k = [&](const std::string& id, double meas, double thr, const std::string& op,
                     const std::string& m_str, const std::string& t_str) {
        const std::string st = evaluate_criterion(id, meas, thr, op, a6.min_se, 0.0, 0.0, false, ev.vacuous_flags);
        ev.criteria.push_back(CriterionResult{id, st, m_str, t_str, false, 0.0, 0.0, 0.0, 0.0, ""});
    };

    // K01: structure and volume.
    double k01_ok = 0.0;
    if (audit.full_mode) {
        if (la.cells_processed == kFullCellCount &&
            la.series_processed == kFullSeriesCount &&
            la.blocks_processed == kFullBlockCount &&
            lb.slices.size() == 3024 && lb.surfaces_count == 252 && lb.calendar_checks == 11088000 &&
            cal.noiseless.size() == 64 && cal.noisy.size() == 1536 && mc.total_runs == 576 &&
            ev.hypotheses.size() == 10 && total_nf == 0 && total_bv == 0 &&
            audit.archives_ok && audit.max_archive_bytes <= kMaxArchiveBytes) {
            k01_ok = 1.0;
        }
    } else {
        if (la.cells_processed > 0 && lb.slices.size() > 0 && cal.noisy.size() > 0 && mc.total_runs > 0 &&
            ev.hypotheses.size() == 10 && total_nf == 0 && total_bv == 0 &&
            audit.archives_ok && audit.max_archive_bytes <= kMaxArchiveBytes) {
            k01_ok = 1.0;
        }
    }
    {
        std::ostringstream ms;
        ms << "A=" << la.cells_processed << "(series=" << la.series_processed << ",blocks=" << la.blocks_processed
           << "),B=" << lb.slices.size() << "(cal=" << lb.calendar_checks << "),C_cal=" << cal.noiseless.size()
           << "+" << cal.noisy.size() << ",C_mc=" << mc.total_runs
           << ",nf=" << total_nf << ",bv=" << total_bv << ",max_gz=" << audit.max_archive_bytes << "B";
        add_k("K01", k01_ok, 1.0, "==", ms.str(),
              "A=243000000000(60750000,2700),B=3024(11088000),C=64+1536+576,nf=0,bv=0,gz<=8MiB");
    }

    // K02..K06: paired anchors with QNT-13/QNT-19 representative.
    auto add_k_anchors = [&](const std::string& id, const std::string& a1_id, const std::string& a2_id) {
        const auto& r1 = get_anch(a1_id);
        const auto& r2 = get_anch(a2_id);
        const AnchorResult* rep = &r1;
        if (r1.status == "tercapai" && r2.status != "tercapai") {
            rep = &r2;
        } else if (r1.status == r2.status) {
            const double n1 = (r1.tolerance > 0.0) ? (r1.abs_error / r1.tolerance) : r1.abs_error;
            const double n2 = (r2.tolerance > 0.0) ? (r2.abs_error / r2.tolerance) : r2.abs_error;
            if (n2 > n1) rep = &r2;
        }
        const std::string st = evaluate_criterion(id, rep->abs_error, rep->tolerance, "<=", 1.0, 0.0, 0.0, false, ev.vacuous_flags);
        ev.criteria.push_back(CriterionResult{
            id, st,
            a1_id + "=" + fmt_sci(r1.abs_error, 3) + "," + a2_id + "=" + fmt_sci(r2.abs_error, 3),
            a1_id + "<=" + fmt_sci(r1.tolerance, 2) + "," + a2_id + "<=" + fmt_sci(r2.tolerance, 2),
            true, rep->anchor_value, rep->estimate, rep->abs_error, rep->tolerance, rep->method
        });
    };
    add_k_anchors("K02", "A1", "A2");
    add_k_anchors("K03", "A3", "A4");
    add_k_anchors("K04", "A5", "A6");
    add_k_anchors("K05", "A7", "A8");
    add_k_anchors("K06", "A9", "A10");

    // K07: H1, H2, H3, H4.
    const double k07_ok = (hyp_ok("H1") && hyp_ok("H2") && hyp_ok("H3") && hyp_ok("H4")) ? 1.0 : 0.0;
    add_k("K07", k07_ok, 1.0, "==",
          "H1=" + std::to_string(la.h1_lee2_violations) + ",H2=" + std::to_string(h2_total_miss) +
              ",H3=" + fmt_fix(h3_prop, 6) + ",H4=" + fmt_fix(h4_prop, 6),
          "H1=0,H2=0,H3>=0.99,H4>=0.99");

    // K08: H5, H6.
    const double k08_ok = (hyp_ok("H5") && hyp_ok("H6")) ? 1.0 : 0.0;
    add_k("K08", k08_ok, 1.0, "==",
          "H5_viol=" + std::to_string(lb.gj_sufficient_violations) +
              "(min_g=" + fmt_fix(lb.gj_sufficient_min_g, 4) + "),H6_viol=" + std::to_string(lb.calendar_violations),
          "H5=0,H6=0");

    // K09: H7, H8.
    const double k09_ok = (hyp_ok("H7") && hyp_ok("H8")) ? 1.0 : 0.0;
    add_k("K09", k09_ok, 1.0, "==",
          "H7=" + fmt_fix(h7_prop, 4) + "(" + std::to_string(cal.h7_pass_count) + "/" + std::to_string(cal.h7_total_count) +
              "),H8_lee=" + std::to_string(cal.h8_lee_violations) + ",H8_grp=" + fmt_fix(h8_group_prop, 4) +
              "(" + std::to_string(cal.h8_groups_pass) + "/" + std::to_string(cal.h8_groups_total) + ")",
          "H7>=0.83,H8_lee=0&grp>=0.90");

    // K10: H9 PLB_MIRROR.
    add_k("K10", static_cast<double>(h9_total_mis), 0.0, "==",
          "H9_mis=" + std::to_string(la.h9_mirror_mismatches) +
              ",self_mir=" + std::to_string(la.h9_self_mirror_series) + "(mis=" + std::to_string(la.h9_self_mirror_mismatches) + ")",
          "H9_mis=0");

    // K11: H10 MC convergence.
    add_k("K11", h10_prop, 0.83, ">=",
          "H10=" + fmt_fix(h10_prop, 4) + "(" + std::to_string(h10_pass) + "/" + std::to_string(mc.slices.size()) +
              ",slopes=[" + fmt_fix(mc_smin, 3) + "," + fmt_fix(mc_smax, 3) + "])",
          "H10>=0.83(>=10/12)");

    // K12: Unique section (QNT-06) + explicit failure conditions (a)-(d).
    const double k12_fail = u.main_claim_failed ? 1.0 : 0.0;
    add_k("K12", k12_fail, 0.0, "==",
          "fail_a=" + std::string(u.fail_cond_a_layer_a_or_detector ? "true" : "false") +
              ",fail_b=" + std::string(u.fail_cond_b_density_or_pricing ? "true" : "false") +
              ",fail_c=" + std::string(u.fail_cond_c_gj_calendar_mirror ? "true" : "false") +
              ",fail_d=" + std::string(u.fail_cond_d_calib_or_mc ? "true" : "false") +
              ",lee_safe_arb=" + std::to_string(u.lee_safe_with_butterfly_arb) +
              ",c2gt4_free=" + std::to_string(u.ssvi_c2_gt4_c1_lt4_arb_free) +
              ",out_only=" + std::to_string(u.arb_outside_grid_only),
          "main_claim_failed=false");

    // K13: Vacuous / hampa detector + real MC SE floor.
    const double k13_ok = (audit.vacuous_probes_passed == 3 && a6.min_se >= kSEFloor && ev.vacuous_flags.empty()) ? 1.0 : 0.0;
    add_k("K13", k13_ok, 1.0, "==",
          "probes=" + std::to_string(audit.vacuous_probes_passed) + "/3,min_se_a6=" + fmt_sci(a6.min_se, 4) +
              ",flags=" + std::to_string(ev.vacuous_flags.size()),
          "probes=3/3,min_se>=1e-12,flags=0");

    // K14: Determinism, worker parity 1/2/4/8, -O0 vs -O2, spec lock, files <= 60, 1 test, loop_allocs=0, budget.
    const std::string sha12 = audit.spec_sha256.size() >= 12 ? audit.spec_sha256.substr(0, 12) : audit.spec_sha256;
    const bool core_ok = audit.parity_match &&
                         audit.spec_sha256.size() == 64 &&
                         audit.tracked_files_count <= kMaxTrackedFiles &&
                         audit.tests_count == 1 &&
                         audit.alloc_probe_active &&
                         audit.loop_allocs == 0 &&
                         total_nf == 0 &&
                         (!audit.compare_provided || audit.compare_match) &&
                         (!audit.o0_o2_checked || audit.o0_o2_match);
    const bool full_in_run_verified = audit.compare_provided && audit.compare_match &&
                                      audit.o0_o2_checked && audit.o0_o2_match;
    const double k14_elapsed = audit.elapsed_sec + ev.anchors_elapsed_sec;
    const bool budget_ok = (k14_elapsed <= kRuntimeLimitSec) && (audit.peak_rss_mb <= kPeakRSSLimitMB);

    std::string k14_status;
    if (core_ok && full_in_run_verified && budget_ok) {
        k14_status = evaluate_criterion("K14", 1.0, 1.0, "==", a6.min_se, 0.0, 0.0, false, ev.vacuous_flags);
    } else if (core_ok) {
        k14_status = "sebagian";
    } else {
        k14_status = evaluate_criterion("K14", 0.0, 1.0, "==", a6.min_se, 0.0, 0.0, false, ev.vacuous_flags);
    }

    std::ostringstream k14m;
    k14m << "parity_1248=" << (audit.parity_match ? "true" : "false") << "(" << audit.parity_hash << ")"
         << ",run1_vs_run2=" << (audit.compare_provided ? (audit.compare_match ? "match" : "mismatch") : "not_provided")
         << ",o0_o2=" << (audit.o0_o2_checked ? (audit.o0_o2_match ? "match(" + audit.o0_o2_hash + ")" : "mismatch") : "selftest_only")
         << ",spec=" << sha12
         << ",files=" << audit.tracked_files_count
         << ",tests=" << audit.tests_count
         << ",loop_allocs=" << audit.loop_allocs
         << ",elapsed=" << fmt_fix(k14_elapsed, 2) << "s"
         << ",rss=" << fmt_fix(audit.peak_rss_mb, 2) << "MB";
    ev.criteria.push_back(CriterionResult{
        "K14", k14_status, k14m.str(),
        "parity=true,run1==run2,o0==o2,spec_locked,files<=60,tests=1,loop_allocs=0,elapsed<=3600s,rss<=2048MB",
        false, 0.0, 0.0, 0.0, 0.0, ""
    });

    return ev;
}

}  // namespace bojagi
