#include "cells.hpp"
#include "eig_tridiag.hpp"
#include "matrix.hpp"
#include "portfolio.hpp"
#include "rng.hpp"
#include "theory.hpp"

#include <algorithm>
#include <cmath>

namespace utsuroi {

static constexpr double kCValues[kNumC] = {0.10, 0.25, 0.50, 0.80};
static constexpr int kNValues[kNumN] = {40, 80, 150, 250};
static constexpr double kRhoValues[kNumRho] = {0.0, 0.70, 0.95, 1.05, 1.40, 2.20, 4.00};

std::vector<CellSpec> build_full_grid_specs(const int r_by_n[4]) {
    std::vector<CellSpec> specs;
    specs.reserve(kTotalCells);
    int cid = 0;
    for (int ci = 0; ci < kNumC; ++ci) {
        for (int ni = 0; ni < kNumN; ++ni) {
            int N = kNValues[ni];
            int T = static_cast<int>(std::llround(static_cast<double>(N) / kCValues[ci]));
            for (int ri = 0; ri < kNumRho; ++ri) {
                for (int si = 0; si < kNumStruct; ++si) {
                    for (int di = 0; di < kNumDist; ++di) {
                        CellSpec sp{};
                        sp.cell_id = cid++;
                        sp.c_idx = ci;
                        sp.n_idx = ni;
                        sp.rho_idx = ri;
                        sp.struct_idx = si;
                        sp.dist_idx = di;
                        sp.c = static_cast<double>(N) / static_cast<double>(T);
                        sp.N = N;
                        sp.T = T;
                        sp.rho = kRhoValues[ri];
                        sp.structure = static_cast<StructureKind>(si);
                        sp.dist = static_cast<DistKind>(di);
                        sp.R = r_by_n[ni];
                        sp.is_placebo = (ri == 0);
                        specs.push_back(sp);
                    }
                }
            }
        }
    }
    return specs;
}

std::vector<CellSpec> build_small_grid_specs() {
    // 16 representative cells (c=0.50, N in {40, 80}, rho in {0.0, 1.40}, S1/S2, Gauss/t5) with R=24
    std::vector<CellSpec> specs;
    int cid = 0;
    const int n_idx_list[2] = {0, 1};
    const int rho_idx_list[2] = {0, 4};
    for (int ni : n_idx_list) {
        int N = kNValues[ni];
        int T = N * 2;  // c = 0.50
        for (int ri : rho_idx_list) {
            for (int si = 0; si < 2; ++si) {
                for (int di = 0; di < 2; ++di) {
                    CellSpec sp{};
                    sp.cell_id = cid++;
                    sp.c_idx = 2;
                    sp.n_idx = ni;
                    sp.rho_idx = ri;
                    sp.struct_idx = si;
                    sp.dist_idx = di;
                    sp.c = 0.50;
                    sp.N = N;
                    sp.T = T;
                    sp.rho = kRhoValues[ri];
                    sp.structure = static_cast<StructureKind>(si);
                    sp.dist = static_cast<DistKind>(di);
                    sp.R = 24;
                    sp.is_placebo = (ri == 0);
                    specs.push_back(sp);
                }
            }
        }
    }
    return specs;
}

struct RunningAcc {
    double sum = 0.0;
    double sum_sq = 0.0;
    void add(double x) {
        sum += x;
        sum_sq += x * x;
    }
    double mean(int n) const { return sum / static_cast<double>(n); }
    double var(int n) const {
        if (n <= 1) return 0.0;
        double m = mean(n);
        double v = (sum_sq - static_cast<double>(n) * m * m) / static_cast<double>(n - 1);
        return v > 0.0 ? v : 0.0;
    }
    double se(int n) const {
        return std::sqrt(var(n) / static_cast<double>(n));
    }
};

CellStats run_single_cell(
    const CellSpec& spec,
    uint64_t base_seed,
    bool collect_pooled_eigs,
    ReplicationWorkspace& ws,
    EigWorkspace& eig_ws) {
    ws.reserve_for(spec.N, spec.T);
    eig_ws.reserve_for(spec.N);

    uint64_t pop_seed = base_seed ^ (static_cast<uint64_t>(spec.cell_id + 1) * 0x9e3779b97f4a7c15ULL);
    PopulationModel pop = build_population(spec.N, spec.T, spec.rho, spec.structure, spec.dist, pop_seed);

    RunningAcc a_lam1, a_tw, a_ks, a_ov1, a_det_rate, a_det_cnt;
    RunningAcc a_fm0, a_fm1, a_fm2, a_fm3;
    RunningAcc a_rm0, a_rm1, a_rm2, a_rm3;
    RunningAcc a_drr02, a_df01, a_df12, a_df23, a_gap23;

    double mu_nt = tw_mu_nt(spec.N, spec.T);
    double sig_nt = tw_sigma_nt(spec.N, spec.T);
    bool do_ks = (spec.rho == 0.0 && spec.dist == DistKind::Gaussian);

    CellStats out{};
    out.spec = spec;
    if (collect_pooled_eigs) {
        out.pooled_eigs_sample.reserve(static_cast<std::size_t>(spec.R) * spec.N);
    }

    for (int rep = 0; rep < spec.R; ++rep) {
        uint64_t rep_seed = base_seed ^
                            (static_cast<uint64_t>(spec.cell_id + 1) * 0xbf58476d1ce4e5b9ULL) ^
                            (static_cast<uint64_t>(rep + 1) * 0x94d049bb133111ebULL);
        Xoshiro256PP rng(rep_seed);

        generate_sample_matrix(pop, rng, ws);
        compute_sample_cov(ws.X, ws.S);
        sym_eig_tridiag(ws.S, ws.V, ws.evals, eig_ws);

        if (collect_pooled_eigs) {
            for (int i = 0; i < spec.N; ++i) {
                out.pooled_eigs_sample.push_back(ws.evals[i]);
            }
        }

        EstimatorEvalResult er = evaluate_replication(pop, ws);

        a_lam1.add(er.lam1);
        a_tw.add((er.lam1 - mu_nt) / sig_nt);
        a_ov1.add(er.overlap1_sq);
        a_det_rate.add(er.detected_spikes >= 1 ? 1.0 : 0.0);
        a_det_cnt.add(static_cast<double>(er.detected_spikes));

        a_fm0.add(er.frob_m0);
        a_fm1.add(er.frob_m1);
        a_fm2.add(er.frob_m2);
        a_fm3.add(er.frob_m3);

        a_rm0.add(er.rr_m0);
        a_rm1.add(er.rr_m1);
        a_rm2.add(er.rr_m2);
        a_rm3.add(er.rr_m3);

        a_drr02.add(er.rr_m0 - er.rr_m2);
        a_df01.add(er.frob_m0 - er.frob_m1);
        a_df12.add(er.frob_m1 - er.frob_m2);
        a_df23.add(er.frob_m2 - er.frob_m3);
        a_gap23.add((er.frob_m2 - er.frob_m3) / std::max(1e-12, er.frob_m3));

        if (do_ks) {
            double ks = 0.0;
            double inv_n = 1.0 / static_cast<double>(spec.N);
            for (int i = 0; i < spec.N; ++i) {
                double f_theo = mp_cdf(ws.evals[i], spec.c, 200);
                double f_lo = static_cast<double>(i) * inv_n;
                double f_hi = static_cast<double>(i + 1) * inv_n;
                ks = std::max(ks, std::fabs(f_hi - f_theo));
                ks = std::max(ks, std::fabs(f_theo - f_lo));
            }
            a_ks.add(ks);
        }
    }

    int R = spec.R;
    out.mean_lam1 = a_lam1.mean(R);
    out.se_lam1 = a_lam1.se(R);
    out.var_lam1 = a_lam1.var(R);
    out.mean_tw_stat = a_tw.mean(R);
    out.std_tw_stat = std::sqrt(a_tw.var(R));
    out.mean_ks_mp = do_ks ? a_ks.mean(R) : 0.0;
    out.mean_overlap1 = a_ov1.mean(R);
    out.se_overlap1 = a_ov1.se(R);
    out.det_rate = a_det_rate.mean(R);
    out.se_det_rate = a_det_rate.se(R);
    out.mean_det_spikes = a_det_cnt.mean(R);
    out.se_det_spikes = a_det_cnt.se(R);

    out.mean_frob_m0 = a_fm0.mean(R);
    out.mean_frob_m1 = a_fm1.mean(R);
    out.mean_frob_m2 = a_fm2.mean(R);
    out.mean_frob_m3 = a_fm3.mean(R);

    out.mean_rr_m0 = a_rm0.mean(R);
    out.se_rr_m0 = a_rm0.se(R);
    out.mean_rr_m1 = a_rm1.mean(R);
    out.mean_rr_m2 = a_rm2.mean(R);
    out.mean_rr_m3 = a_rm3.mean(R);

    out.mean_diff_rr_m0_m2 = a_drr02.mean(R);
    out.se_diff_rr_m0_m2 = a_drr02.se(R);
    out.mean_diff_frob_m0_m1 = a_df01.mean(R);
    out.se_diff_frob_m0_m1 = a_df01.se(R);
    out.mean_diff_frob_m1_m2 = a_df12.mean(R);
    out.se_diff_frob_m1_m2 = a_df12.se(R);
    out.mean_diff_frob_m2_m3 = a_df23.mean(R);
    out.se_diff_frob_m2_m3 = a_df23.se(R);
    out.mean_rel_gap_m2_m3 = a_gap23.mean(R);
    out.se_rel_gap_m2_m3 = a_gap23.se(R);

    return out;
}

}  // namespace utsuroi
