#include "portfolio.hpp"
#include "theory.hpp"

#include <algorithm>
#include <cmath>

namespace utsuroi {

double compute_gmv_risk_ratio(
    const PopulationModel& pop,
    ReplicationWorkspace& ws,
    const std::vector<double>& d_est) {
    const int N = pop.N;
    double* __restrict v1 = ws.v_ones.data();
    double* __restrict w = ws.w_vec.data();

    // v1[i] = v_i^T 1
    for (int i = 0; i < N; ++i) {
        double s = 0.0;
        for (int r = 0; r < N; ++r) s += ws.V(r, i);
        v1[i] = s;
    }

    // unnormalized w = sum_i (v1[i] / d_est[i]) * v_i
    std::fill(w, w + N, 0.0);
    double sum_w = 0.0;
    for (int i = 0; i < N; ++i) {
        double di = std::max(1e-10, d_est[i]);
        double coeff = v1[i] / di;
        sum_w += coeff * v1[i];
        for (int r = 0; r < N; ++r) {
            w[r] += coeff * ws.V(r, i);
        }
    }

    double inv_sum = (std::fabs(sum_w) > 1e-15) ? (1.0 / sum_w) : (1.0 / static_cast<double>(N));
    double w_norm_sq = 0.0;
    for (int r = 0; r < N; ++r) {
        w[r] *= inv_sum;
        w_norm_sq += w[r] * w[r];
    }

    // Out-of-sample variance w^T Sigma w = ||w||^2 + sum_k (ell_k - 1) (u_k^T w)^2
    double oos_var = w_norm_sq;
    for (int k = 0; k < pop.num_spikes; ++k) {
        const double* __restrict uk = pop.u_vecs.data() + static_cast<std::size_t>(k) * N;
        double dot = 0.0;
        for (int r = 0; r < N; ++r) dot += uk[r] * w[r];
        oos_var += pop.spike_m1[k] * (dot * dot);
    }

    return oos_var / pop.oracle_gmv_var;
}

EstimatorEvalResult evaluate_replication(
    const PopulationModel& pop,
    ReplicationWorkspace& ws) {
    compute_denoised_eigenvalues(pop, ws);

    EstimatorEvalResult res{};
    res.frob_m0 = compute_spectral_frob_rel_loss(pop, ws.evals, ws.d_m3);
    res.frob_m1 = compute_spectral_frob_rel_loss(pop, ws.d_m1, ws.d_m3);
    res.frob_m2 = compute_spectral_frob_rel_loss(pop, ws.d_m2, ws.d_m3);
    res.frob_m3 = compute_spectral_frob_rel_loss(pop, ws.d_m3, ws.d_m3);

    res.rr_m0 = compute_gmv_risk_ratio(pop, ws, ws.evals);
    res.rr_m1 = compute_gmv_risk_ratio(pop, ws, ws.d_m1);
    res.rr_m2 = compute_gmv_risk_ratio(pop, ws, ws.d_m2);
    res.rr_m3 = compute_gmv_risk_ratio(pop, ws, ws.d_m3);

    const int N = pop.N;
    res.lam1 = ws.evals[N - 1];
    if (pop.num_spikes > 0) {
        double proj = ws.oracle_proj[N - 1];  // projection of largest eigenvector onto spike 0
        res.overlap1_sq = proj * proj;
    } else {
        // For null (rho == 0), record squared projection onto e_0 = (1, 0, ..., 0)
        res.overlap1_sq = ws.V(0, N - 1) * ws.V(0, N - 1);
    }

    double thresh = mp_edge_upper(pop.c) + 3.0 * tw_sigma_nt(pop.N, pop.T);
    int det = 0;
    for (int i = N - 1; i >= 0; --i) {
        if (ws.evals[i] > thresh) ++det;
        else break;
    }
    res.detected_spikes = det;
    return res;
}

}  // namespace utsuroi
