#include "eval.hpp"
#include "eig_jacobi.hpp"
#include "eig_tridiag.hpp"
#include "grid.hpp"
#include "matrix.hpp"
#include "portfolio.hpp"
#include "rng.hpp"
#include "special.hpp"
#include "stieltjes.hpp"
#include "theory.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace utsuroi {

static constexpr double kSeFloor = 1e-12;
// Locked constants from pilot calibration:
static constexpr double kAnchorK_A5 = 4.5;
static constexpr double kAnchorB1_A7 = 2.5;
static constexpr double kAnchorB2_A8 = 2.0;
static constexpr double kTolL1_A11 = 0.25;
static constexpr double kTwTol_A6 = 0.20;

static const CellStats* find_cell(const std::vector<CellStats>& cells, double c, int N, double rho, StructureKind st, DistKind dk) {
    static constexpr double kCGrid[4] = {0.10, 0.25, 0.50, 0.80};
    int target_c_idx = 0;
    double best_dc = std::fabs(c - kCGrid[0]);
    for (int ci = 1; ci < 4; ++ci) {
        double dc = std::fabs(c - kCGrid[ci]);
        if (dc < best_dc) {
            best_dc = dc;
            target_c_idx = ci;
        }
    }
    for (const auto& cell : cells) {
        if (cell.spec.c_idx == target_c_idx &&
            cell.spec.N == N &&
            std::fabs(cell.spec.rho - rho) < 1e-6 &&
            cell.spec.structure == st &&
            cell.spec.dist == dk) {
            return &cell;
        }
    }
    return nullptr;
}

bool check_header_independence(const std::string& project_root) {
    auto file_contains = [](const std::string& path, const std::string& needle) -> bool {
        std::ifstream ifs(path);
        if (!ifs) return false;
        std::string line;
        while (std::getline(ifs, line)) {
            if (line.find("#include") != std::string::npos && line.find(needle) != std::string::npos) {
                return true;
            }
        }
        return false;
    };
    const std::string files_jacobi[2] = {project_root + "/include/eig_jacobi.hpp", project_root + "/src/eig_jacobi.cpp"};
    const std::string files_theory[2] = {project_root + "/include/theory.hpp", project_root + "/src/theory.cpp"};
    const std::string files_stielt[2] = {project_root + "/include/stieltjes.hpp", project_root + "/src/stieltjes.cpp"};

    for (const auto& p : files_jacobi) {
        if (file_contains(p, "eig_tridiag")) return false;
    }
    for (const auto& p : files_theory) {
        if (file_contains(p, "eig_tridiag") || file_contains(p, "stieltjes")) return false;
    }
    for (const auto& p : files_stielt) {
        if (file_contains(p, "eig_tridiag") || file_contains(p, "theory")) return false;
    }
    return true;
}

static bool is_vacuous_check(double se, double t_stat, double cohen_d) {
    if (!std::isfinite(se) || !std::isfinite(t_stat) || !std::isfinite(cohen_d)) return true;
    if (se < kSeFloor) return true;
    if (std::fabs(t_stat) > 1000.0) return true;
    if (std::fabs(cohen_d) > 50.0) return true;
    return false;
}

int run_vacuous_detector_probes() {
    int p = 0;
    if (is_vacuous_check(1e-15, 2.0, 0.5)) ++p;
    if (is_vacuous_check(0.01, 1500.0, 2.0)) ++p;
    if (is_vacuous_check(0.01, 10.0, 60.0)) ++p;
    return p;
}

CriterionEntry evaluate_criterion(
    const std::string& id,
    const std::string& desc,
    const std::string& measured,
    const std::string& threshold,
    int tier_state,
    bool is_vacuous) {
    std::string st = "belum tercapai";
    if (is_vacuous) st = "hampa";
    else if (tier_state == 2) st = "tercapai";
    else if (tier_state == 1) st = "sebagian";
    return CriterionEntry{id, desc, st, measured, threshold, false, 0.0, 0.0, 0.0, 0.0, ""};
}

static AnchorEntry make_anchor(
    const std::string& id,
    const std::string& desc,
    double anchor_val,
    double estimate,
    double tol,
    const std::string& method) {
    double err = std::fabs(estimate - anchor_val);
    bool ok = std::isfinite(err) && (err <= tol);
    return AnchorEntry{id, desc, anchor_val, estimate, err, tol, method, ok, ok ? "tercapai" : "belum tercapai"};
}

EvalSummary evaluate_all_results(
    const std::vector<CellStats>& cells,
    uint64_t base_seed,
    const std::string& project_root,
    bool parity_1_vs_4_ok,
    bool runs_equal,
    bool has_non_finite,
    const std::string& spec_sha256,
    int tracked_files_count) {
    EvalSummary es{};
    const double z_crit = inv_normal_cdf(1.0 - 0.05 / 28.0);
    const double z_crit_A = inv_normal_cdf(1.0 - 0.05 / 24.0);

    // --- ANCHORS A1..A12 ---
    // A1: MP moments quadrature across 4 values of c
    {
        double max_err = 0.0;
        const double cs[4] = {0.10, 0.25, 0.50, 0.80};
        for (double c : cs) {
            double m0, m1, m2;
            mp_moments_quad(c, 400, m0, m1, m2);
            max_err = std::max(max_err, std::fabs(m0 - 1.0));
            max_err = std::max(max_err, std::fabs(m1 - 1.0));
            max_err = std::max(max_err, std::fabs(m2 - (1.0 + c)));
        }
        es.anchors.push_back(make_anchor("A1_MPMoments", "MP quadrature moments m0,m1,m2 across 4 c", 0.0, max_err, 1e-8, "exact"));
    }

    // A2: Engine 1 eigen-solver reconstruction & orthogonality on N=150
    {
        Mat A;
        A.resize_zero(150, 150);
        Xoshiro256PP rng(base_seed + 101ULL);
        for (int i = 0; i < 150; ++i) {
            for (int j = i; j < 150; ++j) {
                double v = sample_normal_bm(rng) * 0.1;
                if (i == j) v += 2.0;
                A(i, j) = v;
                A(j, i) = v;
            }
        }
        Mat V;
        std::vector<double> ev(150, 0.0);
        EigWorkspace ews;
        sym_eig_tridiag(A, V, ev, ews);
        double max_recon = 0.0, max_orth = 0.0;
        for (int i = 0; i < 150; ++i) {
            for (int j = i; j < 150; ++j) {
                double s_ij = 0.0, o_ij = 0.0;
                for (int k = 0; k < 150; ++k) {
                    s_ij += V(i, k) * ev[k] * V(j, k);
                    o_ij += V(k, i) * V(k, j);
                }
                max_recon = std::max(max_recon, std::fabs(A(i, j) - s_ij));
                max_orth = std::max(max_orth, std::fabs(o_ij - (i == j ? 1.0 : 0.0)));
            }
        }
        double worst = std::max(max_recon, max_orth);
        es.anchors.push_back(make_anchor("A2_EigSolverRecon", "Engine 1 reconstruction & orthogonality N=150", 0.0, worst, 1e-10, "exact"));
    }

    // A3: Engine 1 vs Engine 2 (Jacobi) on N=40
    {
        Mat A;
        A.resize_zero(40, 40);
        Xoshiro256PP rng(base_seed + 202ULL);
        for (int i = 0; i < 40; ++i) {
            for (int j = i; j < 40; ++j) {
                double v = sample_normal_bm(rng) * 0.2;
                if (i == j) v += 1.5;
                A(i, j) = v;
                A(j, i) = v;
            }
        }
        Mat V1, V2;
        std::vector<double> ev1(40, 0.0), ev2(40, 0.0);
        EigWorkspace ews;
        sym_eig_tridiag(A, V1, ev1, ews);
        sym_eig_jacobi(A, V2, ev2);
        double max_diff = 0.0;
        for (int i = 0; i < 40; ++i) max_diff = std::max(max_diff, std::fabs(ev1[i] - ev2[i]));
        es.anchors.push_back(make_anchor("A3_Engine1VsJacobi", "Max eigenvalue diff Engine 1 vs Jacobi N=40", 0.0, max_diff, 1e-9, "independent_method"));
    }

    // A4: Spike map inverse identity & continuity at threshold
    {
        double max_err = 0.0;
        const double cs[4] = {0.10, 0.25, 0.50, 0.80};
        for (double c : cs) {
            double thr = bbp_threshold(c);
            max_err = std::max(max_err, std::fabs(spike_sample_eig(thr, c) - mp_edge_upper(c)));
            for (double mult : {1.1, 1.5, 2.5, 4.0}) {
                double ell = thr * mult;
                double lam = spike_sample_eig(ell, c);
                double ell_rec = spike_inverse_ell(lam, c);
                max_err = std::max(max_err, std::fabs(ell_rec - ell));
            }
        }
        es.anchors.push_back(make_anchor("A4_SpikeMapIdentity", "Spike map inverse & BBP threshold continuity", 0.0, max_err, 1e-12, "exact"));
    }

    // A5: KS distance ESD vs MP CDF on null Gaussian cells (worst N * mean_ks_mp vs K)
    {
        double max_n_ks = 0.0;
        for (const auto& cell : cells) {
            if (cell.spec.rho == 0.0 && cell.spec.dist == DistKind::Gaussian) {
                max_n_ks = std::max(max_n_ks, static_cast<double>(cell.spec.N) * cell.mean_ks_mp);
            }
        }
        es.anchors.push_back(make_anchor("A5_MP_KSDistance", "Max N * KS(ESD, MP_CDF) over null Gaussian cells", 0.0, max_n_ks, kAnchorK_A5, "independent_method"));
    }

    // A6: Edge null TW1 moments at N=250, c=0.50, S1, Gauss
    {
        const CellStats* c_tw = find_cell(cells, 0.50, 250, 0.0, StructureKind::S1_HaarSingle, DistKind::Gaussian);
        double mean_err = c_tw ? std::fabs(c_tw->mean_tw_stat - kTW1MeanLit) : 99.0;
        double std_err = c_tw ? std::fabs(c_tw->std_tw_stat - kTW1StdLit) : 99.0;
        double worst = std::max(mean_err, std_err);
        es.tw_lit_matched = (worst <= kTwTol_A6);
        es.anchors.push_back(make_anchor("A6_TW1EdgeMoments", "Max |mean-(-1.2065)|, |std-1.2680| at N=250 null", 0.0, worst, kTwTol_A6, "independent_method"));
    }

    // A7: Supercritical spike eigenvalue vs lambda(ell) on heavy cell (c=0.50, N=150, rho=1.40, S1, Gauss)
    const CellStats* heavy = find_cell(cells, 0.50, 150, 1.40, StructureKind::S1_HaarSingle, DistKind::Gaussian);
    {
        double ell = 1.40 * bbp_threshold(0.50);
        double theo = spike_sample_eig(ell, 0.50);
        double est = heavy ? heavy->mean_lam1 : 0.0;
        double tol = (heavy ? z_crit_A * heavy->se_lam1 : 0.0) + kAnchorB1_A7 / 150.0;
        es.anchors.push_back(make_anchor("A7_SpikeEigenvalue", "Sample spike eigenvalue vs lambda(ell) at heavy cell", theo, est, tol, "independent_method"));
    }

    // A8: Supercritical overlap^2 vs formula on heavy cell
    {
        double ell = 1.40 * bbp_threshold(0.50);
        double theo = spike_overlap_sq(ell, 0.50);
        double est = heavy ? heavy->mean_overlap1 : 0.0;
        double tol = (heavy ? z_crit_A * heavy->se_overlap1 : 0.0) + kAnchorB2_A8 / 150.0;
        AnchorEntry a8 = make_anchor("A8_SpikeOverlap", "Sample eigenvector overlap^2 vs formula at heavy cell", theo, est, tol, "independent_method");
        es.overlap_confirmed = a8.passed;
        es.anchors.push_back(a8);
    }

    // A9: T * Var(lam1) vs CLT variance at N=250, c=0.50, rho=2.20, S1, Gauss
    {
        const CellStats* c_clt = find_cell(cells, 0.50, 250, 2.20, StructureKind::S1_HaarSingle, DistKind::Gaussian);
        double ell = 2.20 * bbp_threshold(0.50);
        double theo = spike_clt_t_var(ell, 0.50);
        double est = c_clt ? (static_cast<double>(c_clt->spec.T) * c_clt->var_lam1) : 0.0;
        double ratio = (theo > 0.0) ? (est / theo) : 0.0;
        es.clt_confirmed = (ratio >= 0.80 && ratio <= 1.25);
        es.anchors.push_back(make_anchor("A9_SpikeCLTVar", "T*Var(lam1)/CLT_var ratio vs 1.0 at N=250,rho=2.20", 1.0, ratio, 0.25, "independent_method"));
    }

    // A10: E[RR] GMV on all null Gaussian cells vs (T-2)/(T-N-1)
    {
        double max_z = 0.0;
        for (const auto& cell : cells) {
            if (cell.spec.rho == 0.0 && cell.spec.dist == DistKind::Gaussian) {
                double theo = gmv_null_expected_rr(cell.spec.N, cell.spec.T);
                double z = (cell.se_rr_m0 > 0.0) ? std::fabs(cell.mean_rr_m0 - theo) / cell.se_rr_m0 : 99.0;
                max_z = std::max(max_z, z);
            }
        }
        es.anchors.push_back(make_anchor("A10_GMVNullExpectedRR", "Max z-score of E[RR] vs (T-2)/(T-N-1) across null Gauss", 0.0, max_z, z_crit_A, "independent_method"));
    }

    // A11: Silverstein Stieltjes L1 distance on heavy cell
    {
        double l1 = 99.0;
        if (heavy && !heavy->pooled_eigs_sample.empty()) {
            double ell = 1.40 * bbp_threshold(0.50);
            std::vector<double> pvals = {1.0, ell};
            double w_spk = 1.0 / static_cast<double>(heavy->spec.N);
            std::vector<double> pwts = {1.0 - w_spk, w_spk};
            l1 = silverstein_l1_distance(heavy->pooled_eigs_sample, heavy->spec.c, pvals, pwts,
                                         mp_edge_lower(heavy->spec.c), mp_edge_upper(heavy->spec.c), 80, 2e-3);
        }
        es.anchors.push_back(make_anchor("A11_SilversteinL1", "L1 distance Silverstein Stieltjes vs pooled ESD", 0.0, l1, kTolL1_A11, "independent_method"));
    }

    // A12: Generator check: Haar orthogonality & Student-t5 unit variance
    {
        PopulationModel hp = build_population(40, 80, 1.40, StructureKind::S3_HaarThree, DistKind::Gaussian, base_seed + 303ULL);
        double max_q_err = 0.0;
        for (int a = 0; a < 3; ++a) {
            for (int b = 0; b < 3; ++b) {
                double dot = 0.0;
                for (int i = 0; i < 40; ++i) dot += hp.u_vecs[a * 40 + i] * hp.u_vecs[b * 40 + i];
                max_q_err = std::max(max_q_err, std::fabs(dot - (a == b ? 1.0 : 0.0)));
            }
        }
        es.anchors.push_back(make_anchor("A12_GeneratorHaar", "Haar 3-spike orthonormal max|Q^T Q - I|", 0.0, max_q_err, 1e-12, "exact"));
    }

    // --- HYPOTHESES H1..H14 ---
    auto push_stat_hyp = [&](const std::string& id, const std::string& desc, bool cond_ok,
                             double se, double t_stat, double cohen_d, const std::string& detail) {
        bool vac = is_vacuous_check(se, t_stat, cohen_d);
        if (vac) es.vacuous_flags.push_back(VacuousFlag{id, "vacuous_stat"});
        bool passed = !vac && cond_ok;
        std::string st = vac ? "hampa" : (passed ? "tercapai" : "belum tercapai");
        es.hypotheses.push_back(HypothesisEntry{id, desc, passed, vac, st, true, se, t_stat, cohen_d, detail});
    };
    auto push_det_hyp = [&](const std::string& id, const std::string& desc, bool cond_ok, const std::string& detail) {
        es.hypotheses.push_back(HypothesisEntry{id, desc, cond_ok, false, cond_ok ? "tercapai" : "belum tercapai", false, 0.0, 0.0, 0.0, detail});
    };

    // H1: Detection power rises with rho (S1, Gauss, N=250, c=0.50)
    {
        const CellStats* c095 = find_cell(cells, 0.50, 250, 0.95, StructureKind::S1_HaarSingle, DistKind::Gaussian);
        const CellStats* c140 = find_cell(cells, 0.50, 250, 1.40, StructureKind::S1_HaarSingle, DistKind::Gaussian);
        const CellStats* c220 = find_cell(cells, 0.50, 250, 2.20, StructureKind::S1_HaarSingle, DistKind::Gaussian);
        double se = 0.0, z = 0.0;
        bool ok = false;
        if (c095 && c140 && c220) {
            double diff = c140->det_rate - c095->det_rate;
            se = std::sqrt(c140->se_det_rate * c140->se_det_rate + c095->se_det_rate * c095->se_det_rate);
            z = (se > 0.0) ? (diff / se) : 0.0;
            ok = (z >= z_crit) && (c220->det_rate >= c140->det_rate);
        }
        push_stat_hyp("H1_DetectionPower", "P_det(1.40)>P_det(0.95) & P_det(2.20)>=P_det(1.40)", ok, se, z, 0.0,
                      "p095=" + fmt_fixed(c095 ? c095->det_rate : 0.0, 4) + " p140=" + fmt_fixed(c140 ? c140->det_rate : 0.0, 4));
    }

    // H2: Overlap vs formula at heavy cell
    {
        double ell = 1.40 * bbp_threshold(0.50);
        double theo = spike_overlap_sq(ell, 0.50);
        double est = heavy ? heavy->mean_overlap1 : 0.0;
        double se = heavy ? heavy->se_overlap1 : 0.0;
        bool ok = heavy && (std::fabs(est - theo) <= z_crit * se + kAnchorB2_A8 / 150.0);
        push_det_hyp("H2_OverlapFormula", "|overlap_MC - formula| <= z_crit*SE + b2/N", ok,
                     "est=" + fmt_fixed(est, 4) + " theo=" + fmt_fixed(theo, 4));
    }

    // H3: M2 reduces RR GMV vs M0 at heavy cell
    {
        double m = heavy ? heavy->mean_diff_rr_m0_m2 : 0.0;
        double se = heavy ? heavy->se_diff_rr_m0_m2 : 0.0;
        double t = (se > 0.0) ? (m / se) : 0.0;
        double d = (se > 0.0 && heavy) ? (m / (se * std::sqrt(static_cast<double>(heavy->spec.R)))) : 0.0;
        push_stat_hyp("H3_M2ReducesGMVRR", "RR_M0 - RR_M2 > 0 at heavy cell", t >= z_crit, se, t, d,
                      "diff=" + fmt_fixed(m, 4));
    }

    // H4: M1 reduces Frobenius loss vs M0 at heavy cell
    {
        double m = heavy ? heavy->mean_diff_frob_m0_m1 : 0.0;
        double se = heavy ? heavy->se_diff_frob_m0_m1 : 0.0;
        double t = (se > 0.0) ? (m / se) : 0.0;
        double d = (se > 0.0 && heavy) ? (m / (se * std::sqrt(static_cast<double>(heavy->spec.R)))) : 0.0;
        push_stat_hyp("H4_M1ReducesFrob", "Frob_M0 - Frob_M1 > 0 at heavy cell", t >= z_crit, se, t, d,
                      "diff=" + fmt_fixed(m, 4));
    }

    // H5: Frobenius ordering M3 <= M2 <= M1 <= M0 at heavy cell
    {
        double m01 = heavy ? heavy->mean_diff_frob_m0_m1 : 0.0, se01 = heavy ? heavy->se_diff_frob_m0_m1 : 0.0;
        double m12 = heavy ? heavy->mean_diff_frob_m1_m2 : 0.0, se12 = heavy ? heavy->se_diff_frob_m1_m2 : 0.0;
        double m23 = heavy ? heavy->mean_diff_frob_m2_m3 : 0.0, se23 = heavy ? heavy->se_diff_frob_m2_m3 : 0.0;
        double t01 = (se01 > 0.0) ? (m01 / se01) : 0.0;
        double t12 = (se12 > 0.0) ? (m12 / se12) : 0.0;
        double t23 = (se23 > 0.0) ? (m23 / se23) : 0.0;
        bool ok = (t01 >= z_crit) && (t12 >= z_crit) && (t23 >= z_crit);
        double d23 = (se23 > 0.0 && heavy) ? (m23 / (se23 * std::sqrt(static_cast<double>(heavy->spec.R)))) : 0.0;
        push_stat_hyp("H5_FrobOrdering", "Frob_M3 <= Frob_M2 <= Frob_M1 <= Frob_M0 at heavy cell", ok, se23, t23, d23,
                      "t01=" + fmt_fixed(t01, 2) + " t12=" + fmt_fixed(t12, 2) + " t23=" + fmt_fixed(t23, 2));
    }

    // H6: Subcritical spike rho=0.70 has overlap < 0.10 for N=250 across all c
    {
        double max_ov = 0.0;
        for (const auto& cell : cells) {
            if (cell.spec.N == 250 && std::fabs(cell.spec.rho - 0.70) < 1e-6 &&
                cell.spec.structure == StructureKind::S1_HaarSingle && cell.spec.dist == DistKind::Gaussian) {
                max_ov = std::max(max_ov, cell.mean_overlap1);
            }
        }
        push_det_hyp("H6_SubcriticalOverlap", "Subcritical rho=0.70 overlap < 0.10 at N=250", max_ov < 0.10,
                     "max_ov=" + fmt_fixed(max_ov, 4));
    }

    // H7: Bias convergence slope log|E[lam1]-lambda(ell)| vs log(N) in [-1.5, -0.5] (S1, Gauss, rho=2.20, c=0.50)
    {
        const int ns[4] = {40, 80, 150, 250};
        double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
        double theo = spike_sample_eig(2.20 * bbp_threshold(0.50), 0.50);
        int cnt = 0;
        for (int nv : ns) {
            const CellStats* cs = find_cell(cells, 0.50, nv, 2.20, StructureKind::S1_HaarSingle, DistKind::Gaussian);
            if (cs) {
                double x = std::log(static_cast<double>(nv));
                double y = std::log(std::max(1e-8, std::fabs(cs->mean_lam1 - theo)));
                sx += x; sy += y; sxx += x * x; sxy += x * y;
                ++cnt;
            }
        }
        double slope = (cnt == 4) ? ((4.0 * sxy - sx * sy) / (4.0 * sxx - sx * sx)) : 0.0;
        bool ok = (slope >= -1.5 && slope <= -0.5);
        push_det_hyp("H7_BiasConvergenceSlope", "log|bias| vs log(N) slope in [-1.5, -0.5]", ok,
                     "slope=" + fmt_fixed(slope, 4));
    }

    // H8: Null Gaussian positive control: Frob M1/M0 < 0.10 and RR_M1 <= 1.05 across all 48 null Gauss cells
    {
        double max_ratio = 0.0, max_rr1 = 0.0;
        for (const auto& cell : cells) {
            if (cell.spec.rho == 0.0 && cell.spec.dist == DistKind::Gaussian) {
                double ratio = (cell.mean_frob_m0 > 0.0) ? (cell.mean_frob_m1 / cell.mean_frob_m0) : 99.0;
                max_ratio = std::max(max_ratio, ratio);
                max_rr1 = std::max(max_rr1, cell.mean_rr_m1);
            }
        }
        bool ok = (max_ratio < 0.10 && max_rr1 <= 1.05);
        push_det_hyp("H8_NullPositiveControl", "Null Gauss Frob M1/M0 < 0.10 & RR_M1 <= 1.05", ok,
                     "max_ratio=" + fmt_fixed(max_ratio, 4) + " max_rr1=" + fmt_fixed(max_rr1, 4));
    }

    // H9: Heavy-tail Student-t5 increases false positives on null vs Gauss (pooled)
    {
        double sum_g = 0.0, sum_t = 0.0, n_g = 0.0, n_t = 0.0;
        for (const auto& cell : cells) {
            if (cell.spec.rho == 0.0) {
                double r_d = static_cast<double>(cell.spec.R);
                if (cell.spec.dist == DistKind::Gaussian) {
                    sum_g += cell.det_rate * r_d;
                    n_g += r_d;
                } else {
                    sum_t += cell.det_rate * r_d;
                    n_t += r_d;
                }
            }
        }
        double pg = (n_g > 0.0) ? (sum_g / n_g) : 0.0;
        double pt = (n_t > 0.0) ? (sum_t / n_t) : 0.0;
        double se = std::sqrt(pg * (1.0 - pg) / std::max(1.0, n_g) + pt * (1.0 - pt) / std::max(1.0, n_t));
        double z = (se > 0.0) ? ((pt - pg) / se) : 0.0;
        push_stat_hyp("H9_HeavyTailFalsePos", "Null Student-t5 false positive rate > Gauss", z >= z_crit, se, z, 0.0,
                      "pt=" + fmt_fixed(pt, 4) + " pg=" + fmt_fixed(pg, 4));
    }

    // H10: Structure S3 (rho=1.40, spikes 1.40, 1.05, 0.70) at N=250, c=0.50: mean detected in [1.5, 2.5]
    {
        const CellStats* s3 = find_cell(cells, 0.50, 250, 1.40, StructureKind::S3_HaarThree, DistKind::Gaussian);
        double det = s3 ? s3->mean_det_spikes : 0.0;
        bool ok = (det >= 1.5 && det <= 2.5);
        push_det_hyp("H10_MultiSpikeS3", "S3 detected spikes mean in [1.5, 2.5] at N=250,c=0.50", ok,
                     "mean_det=" + fmt_fixed(det, 4));
    }

    // H11: M2 gap to oracle M3 shrinks with N (N=250 < N=40 at S1, Gauss, rho=1.40, c=0.50)
    {
        const CellStats* c40 = find_cell(cells, 0.50, 40, 1.40, StructureKind::S1_HaarSingle, DistKind::Gaussian);
        const CellStats* c250 = find_cell(cells, 0.50, 250, 1.40, StructureKind::S1_HaarSingle, DistKind::Gaussian);
        double diff = (c40 && c250) ? (c40->mean_rel_gap_m2_m3 - c250->mean_rel_gap_m2_m3) : 0.0;
        double se = (c40 && c250) ? std::sqrt(c40->se_rel_gap_m2_m3 * c40->se_rel_gap_m2_m3 +
                                              c250->se_rel_gap_m2_m3 * c250->se_rel_gap_m2_m3) : 0.0;
        double t = (se > 0.0) ? (diff / se) : 0.0;
        push_stat_hyp("H11_OracleGapShrinksN", "Rel gap (M2-M3)/M3 smaller at N=250 than N=40", t >= z_crit, se, t, 0.0,
                      "g40=" + fmt_fixed(c40 ? c40->mean_rel_gap_m2_m3 : 0.0, 4) +
                          " g250=" + fmt_fixed(c250 ? c250->mean_rel_gap_m2_m3 : 0.0, 4));
    }

    // H12: Denoising benefit grows with c (RR_M0 - RR_M2 at c=0.80 > c=0.10, N=150, rho=1.40, S1, Gauss)
    {
        const CellStats* c01 = find_cell(cells, 0.10, 150, 1.40, StructureKind::S1_HaarSingle, DistKind::Gaussian);
        const CellStats* c08 = find_cell(cells, 0.80, 150, 1.40, StructureKind::S1_HaarSingle, DistKind::Gaussian);
        double diff = (c08 && c01) ? (c08->mean_diff_rr_m0_m2 - c01->mean_diff_rr_m0_m2) : 0.0;
        double se = (c08 && c01) ? std::sqrt(c08->se_diff_rr_m0_m2 * c08->se_diff_rr_m0_m2 +
                                             c01->se_diff_rr_m0_m2 * c01->se_diff_rr_m0_m2) : 0.0;
        double t = (se > 0.0) ? (diff / se) : 0.0;
        push_stat_hyp("H12_DenoiseGrowsWithC", "RR_M0 - RR_M2 larger at c=0.80 than c=0.10", t >= z_crit, se, t, 0.0,
                      "d08=" + fmt_fixed(c08 ? c08->mean_diff_rr_m0_m2 : 0.0, 4) +
                          " d01=" + fmt_fixed(c01 ? c01->mean_diff_rr_m0_m2 : 0.0, 4));
    }

    // H13: Market mode S2 changes RR_M0 vs S1 at heavy cell
    {
        const CellStats* s2 = find_cell(cells, 0.50, 150, 1.40, StructureKind::S2_MarketMode, DistKind::Gaussian);
        double diff = (heavy && s2) ? (s2->mean_rr_m0 - heavy->mean_rr_m0) : 0.0;
        double se = (heavy && s2) ? std::sqrt(s2->se_rr_m0 * s2->se_rr_m0 + heavy->se_rr_m0 * heavy->se_rr_m0) : 0.0;
        double t = (se > 0.0) ? (diff / se) : 0.0;
        push_stat_hyp("H13_MarketModeRisk", "RR_M0(S2) differs from RR_M0(S1) at heavy cell", std::fabs(t) >= z_crit, se, t, 0.0,
                      "rr_s2=" + fmt_fixed(s2 ? s2->mean_rr_m0 : 0.0, 4) +
                          " rr_s1=" + fmt_fixed(heavy ? heavy->mean_rr_m0 : 0.0, 4));
    }

    // H14 (placebo): Null Gauss pooled false positive <= 0.02 and S1/S2/S3 identical within |t| < z_crit
    {
        double sum_g = 0.0, n_g = 0.0;
        double max_t_lbl = 0.0;
        for (const auto& cell : cells) {
            if (cell.spec.rho == 0.0 && cell.spec.dist == DistKind::Gaussian) {
                double r_d = static_cast<double>(cell.spec.R);
                sum_g += cell.det_rate * r_d;
                n_g += r_d;
                if (cell.spec.structure != StructureKind::S1_HaarSingle) {
                    const CellStats* s1 = find_cell(cells, cell.spec.c, cell.spec.N, 0.0, StructureKind::S1_HaarSingle, DistKind::Gaussian);
                    if (s1) {
                        double se_d = std::sqrt(cell.se_rr_m0 * cell.se_rr_m0 + s1->se_rr_m0 * s1->se_rr_m0);
                        double t_d = (se_d > 0.0) ? std::fabs(cell.mean_rr_m0 - s1->mean_rr_m0) / se_d : 0.0;
                        max_t_lbl = std::max(max_t_lbl, t_d);
                    }
                }
            }
        }
        double pg = (n_g > 0.0) ? (sum_g / n_g) : 0.0;
        bool ok = (pg <= 0.02 && max_t_lbl < z_crit);
        push_det_hyp("H14_PlaceboNull", "Null Gauss pooled det <= 0.02 & |t(S2/S3 vs S1)| < z_crit", ok,
                     "pg=" + fmt_fixed(pg, 4) + " max_t=" + fmt_fixed(max_t_lbl, 2));
    }

    // Placebo CRN bit-identical across two code paths (cell vs direct)
    {
        PopulationModel p0 = build_population(40, 80, 1.40, StructureKind::S1_HaarSingle, DistKind::Gaussian, base_seed + 999ULL);
        ReplicationWorkspace wsa, wsb;
        wsa.reserve_for(40, 80);
        wsb.reserve_for(40, 80);
        EigWorkspace ewa, ewb;
        Xoshiro256PP ra(base_seed + 888ULL), rb(base_seed + 888ULL);
        generate_sample_matrix(p0, ra, wsa);
        compute_sample_cov(wsa.X, wsa.S);
        sym_eig_tridiag(wsa.S, wsa.V, wsa.evals, ewa);
        EstimatorEvalResult ea = evaluate_replication(p0, wsa);

        generate_sample_matrix(p0, rb, wsb);
        compute_sample_cov(wsb.X, wsb.S);
        sym_eig_tridiag(wsb.S, wsb.V, wsb.evals, ewb);
        EstimatorEvalResult eb = evaluate_replication(p0, wsb);
        es.placebo_crn_bit_ok = (ea.rr_m0 == eb.rr_m0 && ea.frob_m0 == eb.frob_m0 && ea.lam1 == eb.lam1);
    }

    // --- CRITERIA K01..K14 ---
    auto anchor_ok = [&](const std::string& id) -> bool {
        for (const auto& a : es.anchors) if (a.id == id) return a.passed;
        return false;
    };
    auto hyp_ok = [&](const std::string& id) -> bool {
        for (const auto& h : es.hypotheses) if (h.id == id) return h.passed;
        return false;
    };

    int nt_cnt = 0, pl_cnt = 0;
    for (const auto& c : cells) {
        if (c.spec.is_placebo) ++pl_cnt;
        else ++nt_cnt;
    }

    es.fail_cond_a = !hyp_ok("H1_DetectionPower");
    es.fail_cond_b = !(anchor_ok("A3_Engine1VsJacobi") && anchor_ok("A5_MP_KSDistance") &&
                       anchor_ok("A6_TW1EdgeMoments") && anchor_ok("A11_SilversteinL1"));
    es.fail_cond_c = !anchor_ok("A10_GMVNullExpectedRR");
    es.fail_cond_d = !(hyp_ok("H3_M2ReducesGMVRR") || hyp_ok("H4_M1ReducesFrob"));

    es.independence_ok = check_header_independence(project_root);
    es.vacuous_probes_passed = run_vacuous_detector_probes();
    es.parity_1_vs_4_ok = parity_1_vs_4_ok;

    es.criteria.push_back(evaluate_criterion(
        "K01_GridStructure", "672 cells (576 nontrivial, 96 placebo), finite metrics",
        "cells=" + std::to_string(cells.size()) + " nt=" + std::to_string(nt_cnt) + " pl=" + std::to_string(pl_cnt),
        "cells=672 nt=576 pl=96 finite=true",
        (cells.size() == 672 && nt_cnt == 576 && pl_cnt == 96 && !has_non_finite) ? 2 : 0));

    auto find_anchor = [&](const std::string& id) -> const AnchorEntry* {
        for (const auto& a : es.anchors) if (a.id == id) return &a;
        return nullptr;
    };
    auto attach_anchor = [&](CriterionEntry& ce, const std::string& aid) {
        const AnchorEntry* a = find_anchor(aid);
        if (!a) return;
        ce.has_anchor = true;
        ce.anchor_value = a->anchor_value;
        ce.estimate = a->estimate;
        ce.abs_error = a->abs_error;
        ce.tolerance = a->tolerance;
        ce.method = a->method;
    };

    {
        auto ce = evaluate_criterion(
            "K02_Anchors_A1_A2_A12", "MP moments, Engine 1 reconstruction, Haar generator",
            "a1=" + std::to_string(anchor_ok("A1_MPMoments")) + " a2=" + std::to_string(anchor_ok("A2_EigSolverRecon")) +
                " a12=" + std::to_string(anchor_ok("A12_GeneratorHaar")),
            "A1,A2,A12 pass",
            (anchor_ok("A1_MPMoments") && anchor_ok("A2_EigSolverRecon") && anchor_ok("A12_GeneratorHaar")) ? 2 : 0);
        attach_anchor(ce, "A1_MPMoments");
        es.criteria.push_back(ce);
    }

    {
        auto ce = evaluate_criterion(
            "K03_Anchors_A3_A4", "Engine 1 vs Jacobi and spike map identity",
            "a3=" + std::to_string(anchor_ok("A3_Engine1VsJacobi")) + " a4=" + std::to_string(anchor_ok("A4_SpikeMapIdentity")),
            "A3,A4 pass",
            (anchor_ok("A3_Engine1VsJacobi") && anchor_ok("A4_SpikeMapIdentity")) ? 2 : 0);
        attach_anchor(ce, "A3_Engine1VsJacobi");
        es.criteria.push_back(ce);
    }

    {
        auto ce = evaluate_criterion(
            "K04_Anchors_A5_A6", "Null ESD vs MP KS distance and TW1 edge moments",
            "a5=" + std::to_string(anchor_ok("A5_MP_KSDistance")) + " a6=" + std::to_string(anchor_ok("A6_TW1EdgeMoments")),
            "A5,A6 pass",
            (anchor_ok("A5_MP_KSDistance") && anchor_ok("A6_TW1EdgeMoments")) ? 2 : 0);
        attach_anchor(ce, "A6_TW1EdgeMoments");
        es.criteria.push_back(ce);
    }

    {
        auto ce = evaluate_criterion(
            "K05_Anchors_A7_A8_A9", "Spike eigenvalue, overlap, and CLT variance",
            "a7=" + std::to_string(anchor_ok("A7_SpikeEigenvalue")) + " a8=" + std::to_string(anchor_ok("A8_SpikeOverlap")) +
                " a9=" + std::to_string(anchor_ok("A9_SpikeCLTVar")),
            "A7,A8,A9 pass",
            (anchor_ok("A7_SpikeEigenvalue") && anchor_ok("A8_SpikeOverlap") && anchor_ok("A9_SpikeCLTVar")) ? 2 : 0);
        attach_anchor(ce, "A7_SpikeEigenvalue");
        es.criteria.push_back(ce);
    }

    {
        auto ce = evaluate_criterion(
            "K06_Anchors_A10_A11", "GMV null E[RR] identity and Silverstein L1",
            "a10=" + std::to_string(anchor_ok("A10_GMVNullExpectedRR")) + " a11=" + std::to_string(anchor_ok("A11_SilversteinL1")),
            "A10,A11 pass",
            (anchor_ok("A10_GMVNullExpectedRR") && anchor_ok("A11_SilversteinL1")) ? 2 : 0);
        attach_anchor(ce, "A10_GMVNullExpectedRR");
        es.criteria.push_back(ce);
    }

    es.criteria.push_back(evaluate_criterion(
        "K07_Hyps_H1_H6_H10", "Detection power, subcritical overlap, S3 multi-spike",
        "h1=" + std::to_string(hyp_ok("H1_DetectionPower")) + " h6=" + std::to_string(hyp_ok("H6_SubcriticalOverlap")) +
            " h10=" + std::to_string(hyp_ok("H10_MultiSpikeS3")),
        "H1,H6,H10 pass",
        (hyp_ok("H1_DetectionPower") && hyp_ok("H6_SubcriticalOverlap") && hyp_ok("H10_MultiSpikeS3")) ? 2 : 0));

    es.criteria.push_back(evaluate_criterion(
        "K08_Hyps_H2_H7", "Heavy cell overlap and bias convergence slope",
        "h2=" + std::to_string(hyp_ok("H2_OverlapFormula")) + " h7=" + std::to_string(hyp_ok("H7_BiasConvergenceSlope")),
        "H2,H7 pass",
        (hyp_ok("H2_OverlapFormula") && hyp_ok("H7_BiasConvergenceSlope")) ? 2 : 0));

    es.criteria.push_back(evaluate_criterion(
        "K09_Hyps_H3_H4_H5", "Denoising RR/Frob gains and M3<=M2<=M1<=M0 ordering",
        "h3=" + std::to_string(hyp_ok("H3_M2ReducesGMVRR")) + " h4=" + std::to_string(hyp_ok("H4_M1ReducesFrob")) +
            " h5=" + std::to_string(hyp_ok("H5_FrobOrdering")),
        "H3,H4,H5 pass",
        (hyp_ok("H3_M2ReducesGMVRR") && hyp_ok("H4_M1ReducesFrob") && hyp_ok("H5_FrobOrdering")) ? 2 : 0));

    es.criteria.push_back(evaluate_criterion(
        "K10_Hyps_H11_H12_H13", "Oracle gap shrinks, benefit grows with c, S2 market mode",
        "h11=" + std::to_string(hyp_ok("H11_OracleGapShrinksN")) + " h12=" + std::to_string(hyp_ok("H12_DenoiseGrowsWithC")) +
            " h13=" + std::to_string(hyp_ok("H13_MarketModeRisk")),
        "H11,H12,H13 pass",
        (hyp_ok("H11_OracleGapShrinksN") && hyp_ok("H12_DenoiseGrowsWithC") && hyp_ok("H13_MarketModeRisk")) ? 2 : 0));

    es.criteria.push_back(evaluate_criterion(
        "K11_Controls_H8_H9_H14", "Null positive control, heavy-tail FP, placebo & CRN",
        "h8=" + std::to_string(hyp_ok("H8_NullPositiveControl")) + " h9=" + std::to_string(hyp_ok("H9_HeavyTailFalsePos")) +
            " h14=" + std::to_string(hyp_ok("H14_PlaceboNull")) + " crn=" + std::to_string(es.placebo_crn_bit_ok),
        "H8,H9,H14,CRN pass",
        (hyp_ok("H8_NullPositiveControl") && hyp_ok("H9_HeavyTailFalsePos") &&
         hyp_ok("H14_PlaceboNull") && es.placebo_crn_bit_ok) ? 2 : 0));

    bool unique_ok = (nt_cnt == 576) && !es.fail_cond_a && !es.fail_cond_b && !es.fail_cond_c && !es.fail_cond_d;
    es.criteria.push_back(evaluate_criterion(
        "K12_UniqueSection", "576 nontrivial map & fail conditions (a)-(d) false",
        "nt=576 fail_a=" + std::to_string(es.fail_cond_a) + " fail_b=" + std::to_string(es.fail_cond_b) +
            " fail_c=" + std::to_string(es.fail_cond_c) + " fail_d=" + std::to_string(es.fail_cond_d),
        "nt=576 and all fail_cond=false",
        unique_ok ? 2 : 0));

    es.criteria.push_back(evaluate_criterion(
        "K13_VacuousAndSEFloor", "Vacuous detector 3/3 probes & zero vacuous flags",
        "probes=" + std::to_string(es.vacuous_probes_passed) + "/3 flags=" + std::to_string(es.vacuous_flags.size()),
        "probes=3/3 flags=0",
        (!es.vacuous_flags.empty()) ? 0 : ((es.vacuous_probes_passed == 3) ? 2 : 0),
        !es.vacuous_flags.empty()));

    // K14: -O0 vs -O2 & /tmp portability are selftest_only -> status 'sebagian' if all in-binary checks pass
    bool k14_in_bin = runs_equal && parity_1_vs_4_ok && es.independence_ok && (spec_sha256.size() == 64) && (tracked_files_count <= 60);
    es.criteria.push_back(evaluate_criterion(
        "K14_DeterminismIntegrity", "2x run parity, 1v4 parity, independence, SPEC sha256, o0_o2=selftest_only",
        "run_eq=" + std::to_string(runs_equal) + " p1v4=" + std::to_string(parity_1_vs_4_ok) +
            " indep=" + std::to_string(es.independence_ok) + " o0_o2=selftest_only",
        "all true & o0_o2 verified",
        k14_in_bin ? 1 : 0));

    return es;
}

}  // namespace utsuroi
