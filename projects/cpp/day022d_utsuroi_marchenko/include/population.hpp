#pragma once

#include "matrix.hpp"
#include "rng.hpp"

#include <vector>

namespace utsuroi {

enum class StructureKind : int {
    S1_HaarSingle = 0,
    S2_MarketMode = 1,
    S3_HaarThree = 2
};

enum class DistKind : int {
    Gaussian = 0,
    StudentT5 = 1
};

struct PopulationModel {
    int N = 0;
    int T = 0;
    double c = 0.0;
    double rho = 0.0;
    StructureKind structure = StructureKind::S1_HaarSingle;
    DistKind dist = DistKind::Gaussian;

    int num_spikes = 0;
    double spike_ells[3] = {1.0, 1.0, 1.0};
    double spike_sqrt_m1[3] = {0.0, 0.0, 0.0};  // sqrt(ell_k) - 1
    double spike_m1[3] = {0.0, 0.0, 0.0};       // ell_k - 1
    double spike_inv_m1[3] = {0.0, 0.0, 0.0};   // 1/ell_k - 1
    std::vector<double> u_vecs;                 // num_spikes * N
    double sigma_frob_sq = 0.0;
    double oracle_gmv_var = 0.0;                // 1 / (1^T Sigma^{-1} 1)
};

struct ReplicationWorkspace {
    std::vector<double> z_row;
    Mat X;
    Mat S;
    Mat V;
    std::vector<double> evals;
    std::vector<double> d_m1;
    std::vector<double> d_m2;
    std::vector<double> d_m3;
    std::vector<double> v_ones;
    std::vector<double> w_vec;
    std::vector<double> oracle_proj;  // num_spikes * N

    void reserve_for(int N, int T) {
        if (static_cast<int>(z_row.size()) < N) z_row.resize(N, 0.0);
        if (X.rows != T || X.cols != N) X.resize_zero(T, N);
        if (S.rows != N || S.cols != N) S.resize_zero(N, N);
        if (V.rows != N || V.cols != N) V.resize_zero(N, N);
        if (static_cast<int>(evals.size()) < N) evals.resize(N, 0.0);
        if (static_cast<int>(d_m1.size()) < N) d_m1.resize(N, 0.0);
        if (static_cast<int>(d_m2.size()) < N) d_m2.resize(N, 0.0);
        if (static_cast<int>(d_m3.size()) < N) d_m3.resize(N, 0.0);
        if (static_cast<int>(v_ones.size()) < N) v_ones.resize(N, 0.0);
        if (static_cast<int>(w_vec.size()) < N) w_vec.resize(N, 0.0);
        if (static_cast<int>(oracle_proj.size()) < 3 * N) oracle_proj.resize(3 * N, 0.0);
    }
};

PopulationModel build_population(
    int N,
    int T,
    double rho,
    StructureKind structure,
    DistKind dist,
    uint64_t pop_seed);

void generate_sample_matrix(
    const PopulationModel& pop,
    Xoshiro256PP& rng,
    ReplicationWorkspace& ws);

}  // namespace utsuroi
