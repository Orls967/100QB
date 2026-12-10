#pragma once

#include "eig_tridiag.hpp"
#include "population.hpp"

#include <cstdint>
#include <vector>

namespace utsuroi {

constexpr int kNumC = 4;
constexpr int kNumN = 4;
constexpr int kNumRho = 7;
constexpr int kNumStruct = 3;
constexpr int kNumDist = 2;
constexpr int kTotalCells = 672;
constexpr int kNonTrivialCells = 576;
constexpr int kPlaceboCells = 96;

struct CellSpec {
    int cell_id;
    int c_idx;
    int n_idx;
    int rho_idx;
    int struct_idx;
    int dist_idx;

    double c;
    int N;
    int T;
    double rho;
    StructureKind structure;
    DistKind dist;
    int R;
    bool is_placebo;
};

struct CellStats {
    CellSpec spec;
    double mean_lam1 = 0.0;
    double se_lam1 = 0.0;
    double var_lam1 = 0.0;
    double mean_tw_stat = 0.0;
    double std_tw_stat = 0.0;
    double mean_ks_mp = 0.0;
    double mean_overlap1 = 0.0;
    double se_overlap1 = 0.0;
    double det_rate = 0.0;
    double se_det_rate = 0.0;
    double mean_det_spikes = 0.0;
    double se_det_spikes = 0.0;

    double mean_frob_m0 = 0.0;
    double mean_frob_m1 = 0.0;
    double mean_frob_m2 = 0.0;
    double mean_frob_m3 = 0.0;

    double mean_rr_m0 = 0.0;
    double se_rr_m0 = 0.0;
    double mean_rr_m1 = 0.0;
    double mean_rr_m2 = 0.0;
    double mean_rr_m3 = 0.0;

    double mean_diff_rr_m0_m2 = 0.0;
    double se_diff_rr_m0_m2 = 0.0;
    double mean_diff_frob_m0_m1 = 0.0;
    double se_diff_frob_m0_m1 = 0.0;
    double mean_diff_frob_m1_m2 = 0.0;
    double se_diff_frob_m1_m2 = 0.0;
    double mean_diff_frob_m2_m3 = 0.0;
    double se_diff_frob_m2_m3 = 0.0;
    double mean_rel_gap_m2_m3 = 0.0;
    double se_rel_gap_m2_m3 = 0.0;

    std::vector<double> pooled_eigs_sample;  // populated only for designated A11 cell
};

std::vector<CellSpec> build_full_grid_specs(const int r_by_n[4]);
std::vector<CellSpec> build_small_grid_specs();

CellStats run_single_cell(
    const CellSpec& spec,
    uint64_t base_seed,
    bool collect_pooled_eigs,
    ReplicationWorkspace& ws,
    EigWorkspace& eig_ws);

}  // namespace utsuroi
