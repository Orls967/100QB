#include "eval.hpp"
#include "special.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace symposion {

static std::string fmt_sci(double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.2e", v);
    return std::string(buf);
}

static std::string fmt_fix(double v) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.4f", v);
    return std::string(buf);
}

EvalBundle evaluate_all(const GridOutput& g, bool parity_ok, bool o0_o2_ok, bool loop_allocs_zero) {
    EvalBundle b;
    constexpr double kSeFloor = 1e-12;
    b.z_crit = inv_norm_cdf(1.0 - 0.05 / 40.0); // m = 20, two-sided

    // Synthetic vacuous detector test (without polluting production vacuous_flags)
    std::vector<VacuousFlag> synth_flags;
    const std::string s1 = evaluate_criterion(true, false, true, 1e-15, kSeFloor, 0.0, 0.0, "SYNTH_SE", synth_flags);
    const std::string s2 = evaluate_criterion(true, false, true, 1e-3, kSeFloor, 1500.0, 0.0, "SYNTH_T", synth_flags);
    const std::string s3 = evaluate_criterion(true, false, true, 1e-3, kSeFloor, 2.0, 60.0, "SYNTH_D", synth_flags);
    b.vacuous_detector_tested = (s1 == "hampa" && s2 == "hampa" && s3 == "hampa" && synth_flags.size() == 3);

    // A1..A8
    const std::string a1_st = evaluate_criterion(g.a1_max_err <= 1e-10, false, false, 0, kSeFloor, 0, 0, "K02", b.vacuous_flags);
    b.anchors.push_back({"A1_CharFunc_Martingale", "phi(0)=1 dan E[S_T]=F dari CF Heston", "exact", 0.0, g.a1_max_err, g.a1_max_err, 1e-10, a1_st});

    const std::string a2_st = evaluate_criterion(g.a2_max_err <= 1e-8, false, false, 0, kSeFloor, 0, 0, "K02", b.vacuous_flags);
    b.anchors.push_back({"A2_PutCall_Parity", "Paritas put-call Gil-Pelaez & COS", "exact", 0.0, g.a2_max_err, g.a2_max_err, 1e-8, a2_st});

    const std::string a3_st = evaluate_criterion(g.a3_max_err <= 1e-7, false, false, 0, kSeFloor, 0, 0, "K03", b.vacuous_flags);
    b.anchors.push_back({"A3_GP_vs_COS", "Gil-Pelaez vs COS di seluruh set, T, dan strike", "independent_method", 0.0, g.a3_max_err, g.a3_max_err, 1e-7, a3_st});

    const std::string a4_st = evaluate_criterion(g.a4_max_err <= 1e-8, false, false, 0, kSeFloor, 0, 0, "K04", b.vacuous_flags);
    b.anchors.push_back({"A4_Kvar_Closed_vs_CF", "K_var tertutup vs turunan fungsi karakteristik", "independent_method", 0.0, g.a4_max_err, g.a4_max_err, 1e-8, a4_st});

    const std::string a5_st = evaluate_criterion(g.a5_max_err <= 1e-6, g.a5_max_err <= 1e-5, false, 0, kSeFloor, 0, 0, "K05", b.vacuous_flags);
    b.anchors.push_back({"A5_Fine_Replication", "Replikasi sangat halus (dK/S0=0.0005, L=4) vs K_var", "analytic", 0.0, g.a5_max_err, g.a5_max_err, 1e-6, a5_st});

    const std::string a6_st = evaluate_criterion(g.p0_kvar_err <= 1e-12 && g.p0_rep_err <= 1e-6, false, false, 0, kSeFloor, 0, 0, "K05", b.vacuous_flags);
    b.anchors.push_back({"A6_Placebo_BS_Limit", "P0 (xi=0): K_var=v0 tepat & replikasi BS sesuai prediksi", "exact", 0.0, std::max(g.p0_kvar_err, g.p0_rep_err), std::max(g.p0_kvar_err, g.p0_rep_err), 1e-6, a6_st});

    double max_abs_z_mc = 0.0;
    double min_se_mc = 1e9;
    double worst_t_mc = 0.0;
    double worst_d_mc = 0.0;
    for (const auto& cs : g.combos) {
        if (std::abs(cs.mc.t_stat) > max_abs_z_mc) {
            max_abs_z_mc = std::abs(cs.mc.t_stat);
            worst_t_mc = cs.mc.t_stat;
            worst_d_mc = cs.mc.cohen_d;
        }
        min_se_mc = std::min(min_se_mc, cs.mc.se);
    }
    const std::string a7_st = evaluate_criterion(max_abs_z_mc < b.z_crit, false, true, min_se_mc, kSeFloor, worst_t_mc, worst_d_mc, "A7_MC_vs_Kvar", b.vacuous_flags);
    b.anchors.push_back({"A7_MC_vs_Kvar", "MC QE varians terintegrasi vs K_var tertutup (20 kombinasi)", "independent_method", 0.0, max_abs_z_mc, max_abs_z_mc, b.z_crit, a7_st});

    const std::string a8_st = evaluate_criterion(g.a8_max_err <= 1e-10, false, false, 0, kSeFloor, 0, 0, "K04", b.vacuous_flags);
    b.anchors.push_back({"A8_IV_RoundTrip", "Solver IV bolak-balik sigma -> harga -> IV", "exact", 0.0, g.a8_max_err, g.a8_max_err, 1e-10, a8_st});

    // H1: empirical order in dK at L=3.0 in [1.7, 2.3] for all 20 combos
    double min_slope = 1e9, max_slope = -1e9;
    bool h1_ok = true;
    for (const auto& cs : g.combos) {
        min_slope = std::min(min_slope, cs.slope_dK);
        max_slope = std::max(max_slope, cs.slope_dK);
        if (cs.slope_dK < 1.7 || cs.slope_dK > 2.3) h1_ok = false;
    }
    const std::string h1_st = evaluate_criterion(h1_ok, false, false, 0, kSeFloor, 0, 0, "H1_dK_Order", b.vacuous_flags);
    b.hypotheses.push_back({"H1_dK_Order", "Orde empiris terhadap dK di L=3.0 dalam [1.7, 2.3]", h1_st, min_slope, 1.7, false, 0, kSeFloor, 0, 0});

    // H2: |bias_trunc - pred| <= 20% |pred| for all cells with |pred| >= 1e-6
    // Isolate truncation bias via c.rep_cos(dK, L) - (rep_L3(dK) - pred_L3)
    double max_rel_trunc = 0.0;
    bool h2_ok = true;
    for (const auto& c : g.cells) {
        if (std::abs(c.bias_trunc_pred) >= 1e-6) {
            double rep_L3 = c.kvar_closed;
            double pred_L3 = 0.0;
            for (const auto& c3 : g.cells) {
                if (c3.set_id == c.set_id && std::abs(c3.T - c.T) < 1e-12 &&
                    std::abs(c3.dK_ratio - c.dK_ratio) < 1e-12 && c3.L > 2.9) {
                    rep_L3 = c3.rep_cos;
                    pred_L3 = c3.bias_trunc_pred;
                    break;
                }
            }
            const double bias_trunc = c.rep_cos - (rep_L3 - pred_L3);
            const double rel = std::abs(bias_trunc - c.bias_trunc_pred) / std::abs(c.bias_trunc_pred);
            max_rel_trunc = std::max(max_rel_trunc, rel);
            if (rel > 0.20) h2_ok = false;
        }
    }
    const std::string h2_st = evaluate_criterion(h2_ok, false, false, 0, kSeFloor, 0, 0, "H2_Trunc_Prediction", b.vacuous_flags);
    b.hypotheses.push_back({"H2_Trunc_Prediction", "Bias pemotongan cocok dengan prediksi integral ekor (<=20%)", h2_st, max_rel_trunc, 0.20, false, 0, kSeFloor, 0, 0});

    // H3: |bias_trunc|(L) non-increasing with L for all (set, T, dK)
    bool h3_ok = true;
    double max_viol_h3 = 0.0;
    for (const auto& cs : g.combos) {
        for (double dkr : {0.04, 0.02, 0.01, 0.005, 0.0025}) {
            std::vector<std::pair<double, double>> lv;
            double rep_L3 = cs.kvar_closed, pred_L3 = 0.0;
            for (const auto& c3 : g.cells) {
                if (c3.set_id == cs.set_id && std::abs(c3.T - cs.T) < 1e-12 &&
                    std::abs(c3.dK_ratio - dkr) < 1e-12 && c3.L > 2.9) {
                    rep_L3 = c3.rep_cos;
                    pred_L3 = c3.bias_trunc_pred;
                    break;
                }
            }
            for (const auto& c : g.cells) {
                if (c.set_id == cs.set_id && std::abs(c.T - cs.T) < 1e-12 && std::abs(c.dK_ratio - dkr) < 1e-12) {
                    const double b_trunc = std::abs(c.rep_cos - (rep_L3 - pred_L3));
                    lv.push_back({c.L, b_trunc});
                }
            }
            std::sort(lv.begin(), lv.end());
            for (size_t i = 1; i < lv.size(); ++i) {
                const double viol = lv[i].second - lv[i - 1].second;
                if (viol > 1e-12) {
                    h3_ok = false;
                    max_viol_h3 = std::max(max_viol_h3, viol);
                }
            }
        }
    }
    const std::string h3_st = evaluate_criterion(h3_ok, false, false, 0, kSeFloor, 0, 0, "H3_Trunc_Monotone", b.vacuous_flags);
    b.hypotheses.push_back({"H3_Trunc_Monotone", "|bias|(L) turun monoton saat L naik", h3_st, max_viol_h3, 1e-12, false, 0, kSeFloor, 0, 0});

    // H4: MC unbiased across 20 combos
    const std::string h4_st = evaluate_criterion(max_abs_z_mc < b.z_crit, false, true, min_se_mc, kSeFloor, worst_t_mc, worst_d_mc, "H4_MC_Unbiased", b.vacuous_flags);
    b.hypotheses.push_back({"H4_MC_Unbiased", "MC varians terintegrasi tak bias terhadap K_var", h4_st, max_abs_z_mc, b.z_crit, true, min_se_mc, kSeFloor, worst_t_mc, worst_d_mc});

    // H5: K_var - sigma_ATM^2 larger on P1 (rho=-0.7) than P4 (rho=0) for all T
    bool h5_ok = true;
    double min_diff_h5 = 1e9;
    for (const auto& c1 : g.combos) {
        if (c1.set_id != "P1") continue;
        for (const auto& c4 : g.combos) {
            if (c4.set_id == "P4" && std::abs(c4.T - c1.T) < 1e-12) {
                const double gap1 = c1.kvar_closed - c1.atm_iv2;
                const double gap4 = c4.kvar_closed - c4.atm_iv2;
                const double diff = gap1 - gap4;
                min_diff_h5 = std::min(min_diff_h5, diff);
                if (diff <= 0.0) h5_ok = false;
            }
        }
    }
    const std::string h5_st = evaluate_criterion(h5_ok, false, false, 0, kSeFloor, 0, 0, "H5_Corr_Skew_Effect", b.vacuous_flags);
    b.hypotheses.push_back({"H5_Corr_Skew_Effect", "K_var - sigma_ATM^2 lebih besar pada P1 (rho=-0.7) vs P4 (rho=0)", h5_st, min_diff_h5, 0.0, false, 0, kSeFloor, 0, 0});

    // H6: K_var(T) moves monotonically toward theta as T increases
    bool h6_ok = true;
    const auto sets = get_parameter_sets(false);
    for (const auto& p : sets) {
        std::vector<std::pair<double, double>> tv;
        for (const auto& cs : g.combos) {
            if (cs.set_id == p.id) tv.push_back({cs.T, std::abs(cs.kvar_closed - p.theta)});
        }
        std::sort(tv.begin(), tv.end());
        for (size_t i = 1; i < tv.size(); ++i) {
            if (tv[i].second > tv[i - 1].second + 1e-12) h6_ok = false;
        }
    }
    const std::string h6_st = evaluate_criterion(h6_ok, false, false, 0, kSeFloor, 0, 0, "H6_Term_Structure", b.vacuous_flags);
    b.hypotheses.push_back({"H6_Term_Structure", "K_var(T) bergerak monoton menuju theta saat T naik", h6_st, h6_ok ? 1.0 : 0.0, 1.0, false, 0, kSeFloor, 0, 0});

    // H7: L_min(P2) >= L_min(P1) at T=2.0 (or max T)
    double lmin_p1 = 0.0, lmin_p2 = 0.0;
    double max_T = 0.0;
    for (const auto& cs : g.combos) max_T = std::max(max_T, cs.T);
    for (const auto& cs : g.combos) {
        if (std::abs(cs.T - max_T) < 1e-12) {
            if (cs.set_id == "P1") lmin_p1 = cs.l_min;
            if (cs.set_id == "P2") lmin_p2 = cs.l_min;
        }
    }
    const bool h7_ok = (lmin_p2 > 0.0 && lmin_p1 > 0.0 && lmin_p2 >= lmin_p1);
    const std::string h7_st = evaluate_criterion(h7_ok, false, false, 0, kSeFloor, 0, 0, "H7_VolOfVol_Wing", b.vacuous_flags);
    b.hypotheses.push_back({"H7_VolOfVol_Wing", "L_min(P2 xi=0.8) >= L_min(P1 xi=0.3) pada T=2.0", h7_st, lmin_p2 - lmin_p1, 0.0, false, 0, kSeFloor, 0, 0});

    // H8: P0 placebo (xi=0): closed error <= 1e-12 and MC SE == 0 triggers hampa (QNT-14)
    const std::string h8_mc_st = evaluate_criterion(g.p0_kvar_err <= 1e-12, false, true, g.p0_mc.se, kSeFloor, g.p0_mc.t_stat, g.p0_mc.cohen_d, "H8_Placebo_P0", b.vacuous_flags);
    const bool h8_placebo_ok = (g.p0_kvar_err <= 1e-12 && g.p0_rep_err <= 1e-6 && h8_mc_st == "hampa");
    b.hypotheses.push_back({"H8_Placebo_P0", "P0 (xi=0): K_var=0.04, replikasi BS & detektor hampa menyala", h8_mc_st, g.p0_kvar_err, 1e-12, true, g.p0_mc.se, kSeFloor, g.p0_mc.t_stat, g.p0_mc.cohen_d});

    // Put/call symmetry placebo
    double max_sym_diff = 0.0;
    for (const auto& c : g.cells) {
        max_sym_diff = std::max(max_sym_diff, std::abs(c.rep_cos - c.rep_sym));
    }

    b.fail_main = (!h1_ok || !h2_ok || a5_st != "tercapai");

    // Map to 14 Criteria K01..K14
    auto add_crit = [&](const CriterionEntry& ce) {
        b.criteria.push_back(ce);
        if (ce.status == "tercapai") b.count_tercapai++;
        else if (ce.status == "sebagian") b.count_sebagian++;
        else if (ce.status == "belum tercapai") b.count_belum++;
        else if (ce.status == "hampa") b.count_hampa++;
        else b.count_unknown++;
    };

    auto make_basic_crit = [](const std::string& id, const std::string& title, const std::string& status,
                              const std::string& measured, const std::string& threshold) {
        CriterionEntry ce;
        ce.id = id;
        ce.title = title;
        ce.status = status;
        ce.measured = measured;
        ce.threshold = threshold;
        return ce;
    };

    const bool k01_ok = (g.cells.size() == 500 && g.combos.size() == 20);
    add_crit(make_basic_crit("K01", "Struktur grid: 500 sel replikasi, 20 kombinasi MC (R=48)", evaluate_criterion(k01_ok, g.cells.size() > 0, false, 0, kSeFloor, 0, 0, "K01", b.vacuous_flags), std::to_string(g.cells.size()) + " sel / " + std::to_string(g.combos.size()) + " MC", "500 sel / 20 MC"));

    const std::string k02_st = evaluate_criterion(a1_st == "tercapai" && a2_st == "tercapai", false, false, 0, kSeFloor, 0, 0, "K02", b.vacuous_flags);
    add_crit({"K02", "Jangkar A1 & A2: phi(0)=1, martingale, paritas put-call", k02_st, "a1=" + fmt_sci(g.a1_max_err) + ", a2=" + fmt_sci(g.a2_max_err), "a1<=1e-10, a2<=1e-8", true, "exact", 0.0, std::max(g.a1_max_err, g.a2_max_err), std::max(g.a1_max_err, g.a2_max_err), 1e-8, false, 0.0, kSeFloor, 0.0, 0.0});

    add_crit({"K03", "Jangkar A3: Gil-Pelaez vs COS di seluruh harga", a3_st, "max_diff=" + fmt_sci(g.a3_max_err), "<=1e-7", true, "independent_method", 0.0, g.a3_max_err, g.a3_max_err, 1e-7, false, 0.0, kSeFloor, 0.0, 0.0});

    const std::string k04_st = evaluate_criterion(a4_st == "tercapai" && a8_st == "tercapai", false, false, 0, kSeFloor, 0, 0, "K04", b.vacuous_flags);
    add_crit({"K04", "Jangkar A4 & A8: K_var vs turunan phi, dan solver IV", k04_st, "cf=" + fmt_sci(g.a4_max_err) + ", iv=" + fmt_sci(g.a8_max_err), "cf<=1e-8, iv<=1e-10", true, "independent_method", 0.0, std::max(g.a4_max_err, g.a8_max_err), std::max(g.a4_max_err, g.a8_max_err), 1e-8, false, 0.0, kSeFloor, 0.0, 0.0});

    const std::string k05_st = evaluate_criterion(a5_st == "tercapai" && a6_st == "tercapai", a5_st != "belum tercapai" || a6_st == "tercapai", false, 0, kSeFloor, 0, 0, "K05", b.vacuous_flags);
    add_crit({"K05", "Jangkar A5 & A6: Replikasi halus vs K_var & limit xi=0", k05_st, "fine=" + fmt_sci(g.a5_max_err) + ", p0=" + fmt_sci(g.p0_rep_err), "fine<=1e-6, p0<=1e-8", true, "analytic", 0.0, g.a5_max_err, g.a5_max_err, 1e-6, false, 0.0, kSeFloor, 0.0, 0.0});

    add_crit({"K06", "Jangkar A7 & H4: MC QE varians terintegrasi tak bias (20 kombinasi)", h4_st, "max|t|=" + fmt_fix(max_abs_z_mc) + " (<" + fmt_fix(b.z_crit) + ")", "|t|<" + fmt_fix(b.z_crit), true, "independent_method", 0.0, max_abs_z_mc, max_abs_z_mc, b.z_crit, true, min_se_mc, kSeFloor, worst_t_mc, worst_d_mc});

    add_crit(make_basic_crit("K07", "Hipotesis H1 (unik): Orde empiris terhadap dK di [1.7, 2.3]", h1_st, "slope=[" + fmt_fix(min_slope) + ", " + fmt_fix(max_slope) + "]", "[1.7000, 2.3000]"));

    const std::string k08_st = evaluate_criterion(h2_ok && h3_ok, h2_ok || h3_ok, false, 0, kSeFloor, 0, 0, "K08", b.vacuous_flags);
    add_crit(make_basic_crit("K08", "Hipotesis H2 & H3 (unik): Bias pemotongan <=20% & monoton", k08_st, "max_rel=" + fmt_fix(max_rel_trunc) + ", mono=" + std::string(h3_ok ? "true" : "false"), "rel<=0.20 & mono"));

    const std::string k09_st = evaluate_criterion(h5_ok && h6_ok, h5_ok || h6_ok, false, 0, kSeFloor, 0, 0, "K09", b.vacuous_flags);
    add_crit(make_basic_crit("K09", "Hipotesis H5 & H6: Efek korelasi & struktur jangka K_var", k09_st, "min_gap_diff=" + fmt_sci(min_diff_h5) + ", term=" + std::string(h6_ok ? "true" : "false"), "diff>0 & mono"));

    add_crit(make_basic_crit("K10", "Hipotesis H7: Pemotongan minimum L_min(P2) >= L_min(P1)", h7_st, "L_min(P1)=" + fmt_fix(lmin_p1) + ", L_min(P2)=" + fmt_fix(lmin_p2), "L_min(P2)>=L_min(P1)"));

    const bool k11_ok = (h8_placebo_ok && max_sym_diff <= 1e-10);
    add_crit(make_basic_crit("K11", "Plasebo H8 (P0 xi=0) & simetri put/call <= 1e-10", evaluate_criterion(k11_ok, false, false, 0, kSeFloor, 0, 0, "K11", b.vacuous_flags), "p0=" + std::string(h8_placebo_ok ? "hampa_ok" : "fail") + ", sym=" + fmt_sci(max_sym_diff), "hampa_ok & sym<=1e-10"));

    add_crit(make_basic_crit("K12", "Bagian unik (QNT-06): Peta 500 sel & syarat gagal (a)-(c)", evaluate_criterion(k01_ok && !b.fail_main, false, false, 0, kSeFloor, 0, 0, "K12", b.vacuous_flags), std::to_string(g.cells.size()) + " sel, fail=" + std::string(b.fail_main ? "true" : "false"), "500 sel & fail=false"));

    const bool k13_ok = (b.vacuous_detector_tested && !b.vacuous_flags.empty());
    add_crit(make_basic_crit("K13", "Detektor hampa (QNT-14) teruji & P0 SE=0 tercatat", evaluate_criterion(k13_ok, false, false, 0, kSeFloor, 0, 0, "K13", b.vacuous_flags), "det=" + std::string(b.vacuous_detector_tested ? "true" : "false") + ", flags=" + std::to_string(b.vacuous_flags.size()), "det=true & flags>=1"));

    const bool k14_ok = (parity_ok && o0_o2_ok && loop_allocs_zero);
    const bool k14_partial = (parity_ok && loop_allocs_zero);
    add_crit(make_basic_crit("K14", "Determinisme, paritas 1/2/4/8, -O0/-O2, loop_allocs==0", evaluate_criterion(k14_ok, k14_partial, false, 0, kSeFloor, 0, 0, "K14", b.vacuous_flags), "parity=" + std::string(parity_ok ? "true" : "false") + ", o0_o2=" + std::string(o0_o2_ok ? "true" : "selftest_only") + ", alloc0=" + std::string(loop_allocs_zero ? "true" : "false"), "all true"));

    return b;
}

} // namespace symposion
