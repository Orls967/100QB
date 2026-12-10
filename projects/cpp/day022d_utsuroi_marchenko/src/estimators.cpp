#include "estimators.hpp"
#include "theory.hpp"

#include <algorithm>
#include <cmath>

namespace utsuroi {

void compute_denoised_eigenvalues(
    const PopulationModel& pop,
    ReplicationWorkspace& ws) {
    const int N = pop.N;
    const double b_N = mp_edge_upper(pop.c);

    // M1: MP clipping (replace bulk <= b_N with mean of clipped eigenvalues, preserve trace)
    double bulk_sum = 0.0;
    int bulk_cnt = 0;
    for (int i = 0; i < N; ++i) {
        double lam = ws.evals[i];
        if (lam <= b_N) {
            bulk_sum += lam;
            ++bulk_cnt;
        }
    }
    double bulk_mean = (bulk_cnt > 0) ? std::max(1e-8, bulk_sum / static_cast<double>(bulk_cnt)) : 1.0;
    for (int i = 0; i < N; ++i) {
        double lam = ws.evals[i];
        ws.d_m1[i] = (lam <= b_N) ? bulk_mean : lam;
    }

    // M2: Spike inverse shrinker (lam > b_N -> ell_hat(lam); else -> 1.0)
    for (int i = 0; i < N; ++i) {
        double lam = ws.evals[i];
        ws.d_m2[i] = (lam > b_N) ? spike_inverse_ell(lam, pop.c) : 1.0;
    }

    // M3: Rotation-invariant oracle d_i = v_i^T Sigma v_i = 1 + sum_k (ell_k - 1) (v_i^T u_k)^2
    for (int i = 0; i < N; ++i) {
        double d_orc = 1.0;
        for (int k = 0; k < pop.num_spikes; ++k) {
            const double* __restrict uk = pop.u_vecs.data() + static_cast<std::size_t>(k) * N;
            double dot = 0.0;
            for (int r = 0; r < N; ++r) {
                dot += ws.V(r, i) * uk[r];
            }
            ws.oracle_proj[static_cast<std::size_t>(k) * N + i] = dot;
            d_orc += pop.spike_m1[k] * (dot * dot);
        }
        ws.d_m3[i] = std::max(1e-8, d_orc);
    }
}

double compute_spectral_frob_rel_loss(
    const PopulationModel& pop,
    const std::vector<double>& d_est,
    const std::vector<double>& d_oracle) {
    // ||V diag(d_est) V^T - Sigma||_F^2 = sum_i d_est[i]^2 + ||Sigma||_F^2 - 2 * sum_i d_est[i] * d_oracle[i]
    const int N = pop.N;
    double sum_sq = 0.0;
    double cross = 0.0;
    for (int i = 0; i < N; ++i) {
        double de = d_est[i];
        sum_sq += de * de;
        cross += de * d_oracle[i];
    }
    double diff_sq = sum_sq + pop.sigma_frob_sq - 2.0 * cross;
    if (diff_sq < 0.0) diff_sq = 0.0;
    return diff_sq / pop.sigma_frob_sq;
}

}  // namespace utsuroi
