#include "population.hpp"
#include "special.hpp"

#include <cmath>

namespace utsuroi {

PopulationModel build_population(
    int N,
    int T,
    double rho,
    StructureKind structure,
    DistKind dist,
    uint64_t pop_seed) {
    PopulationModel pop;
    pop.N = N;
    pop.T = T;
    pop.c = static_cast<double>(N) / static_cast<double>(T);
    pop.rho = rho;
    pop.structure = structure;
    pop.dist = dist;

    double bbp = 1.0 + std::sqrt(pop.c);
    if (rho <= 0.0) {
        pop.num_spikes = 0;
    } else if (structure == StructureKind::S3_HaarThree) {
        pop.num_spikes = 3;
        double mults[3] = {1.0, 0.75, 0.50};
        for (int k = 0; k < 3; ++k) {
            double ell = std::max(1.0, rho * mults[k] * bbp);
            pop.spike_ells[k] = ell;
        }
    } else {
        pop.num_spikes = 1;
        pop.spike_ells[0] = std::max(1.0, rho * bbp);
    }

    for (int k = 0; k < pop.num_spikes; ++k) {
        pop.spike_sqrt_m1[k] = std::sqrt(pop.spike_ells[k]) - 1.0;
        pop.spike_m1[k] = pop.spike_ells[k] - 1.0;
        pop.spike_inv_m1[k] = (1.0 / pop.spike_ells[k]) - 1.0;
    }

    pop.u_vecs.assign(static_cast<std::size_t>(pop.num_spikes) * N, 0.0);
    if (pop.num_spikes > 0) {
        if (structure == StructureKind::S2_MarketMode) {
            double val = 1.0 / std::sqrt(static_cast<double>(N));
            for (int i = 0; i < N; ++i) pop.u_vecs[i] = val;
        } else {
            Xoshiro256PP rng(pop_seed);
            for (int k = 0; k < pop.num_spikes; ++k) {
                double* uk = pop.u_vecs.data() + static_cast<std::size_t>(k) * N;
                for (int i = 0; i < N; ++i) {
                    uk[i] = sample_normal_bm(rng);
                }
                // Gram-Schmidt orthonormalization against previous spikes
                for (int p = 0; p < k; ++p) {
                    const double* up = pop.u_vecs.data() + static_cast<std::size_t>(p) * N;
                    double dot = 0.0;
                    for (int i = 0; i < N; ++i) dot += uk[i] * up[i];
                    for (int i = 0; i < N; ++i) uk[i] -= dot * up[i];
                }
                double norm = 0.0;
                for (int i = 0; i < N; ++i) norm += uk[i] * uk[i];
                double inv_norm = 1.0 / std::sqrt(norm);
                for (int i = 0; i < N; ++i) uk[i] *= inv_norm;
            }
        }
    }

    // ||Sigma||_F^2 = (N - num_spikes) * 1^2 + sum_k ell_k^2
    pop.sigma_frob_sq = static_cast<double>(N - pop.num_spikes);
    for (int k = 0; k < pop.num_spikes; ++k) {
        pop.sigma_frob_sq += pop.spike_ells[k] * pop.spike_ells[k];
    }

    // 1^T Sigma^{-1} 1 = N + sum_k (1/ell_k - 1) * (1^T u_k)^2
    double ones_inv_ones = static_cast<double>(N);
    for (int k = 0; k < pop.num_spikes; ++k) {
        const double* uk = pop.u_vecs.data() + static_cast<std::size_t>(k) * N;
        double sum_u = 0.0;
        for (int i = 0; i < N; ++i) sum_u += uk[i];
        ones_inv_ones += pop.spike_inv_m1[k] * (sum_u * sum_u);
    }
    pop.oracle_gmv_var = 1.0 / ones_inv_ones;

    return pop;
}

void generate_sample_matrix(
    const PopulationModel& pop,
    Xoshiro256PP& rng,
    ReplicationWorkspace& ws) {
    const int T = pop.T;
    const int N = pop.N;
    double* __restrict xp = ws.X.data.data();
    double* __restrict zp = ws.z_row.data();

    for (int t = 0; t < T; ++t) {
        if (pop.dist == DistKind::Gaussian) {
            for (int i = 0; i < N; ++i) zp[i] = sample_normal_bm(rng);
        } else {
            for (int i = 0; i < N; ++i) zp[i] = sample_student_t_unit(rng, 5.0);
        }

        double* __restrict row = xp + static_cast<std::size_t>(t) * N;
        for (int i = 0; i < N; ++i) row[i] = zp[i];

        for (int k = 0; k < pop.num_spikes; ++k) {
            const double* __restrict uk = pop.u_vecs.data() + static_cast<std::size_t>(k) * N;
            double dot = 0.0;
            for (int i = 0; i < N; ++i) dot += zp[i] * uk[i];
            double coeff = pop.spike_sqrt_m1[k] * dot;
            for (int i = 0; i < N; ++i) row[i] += coeff * uk[i];
        }
    }
}

}  // namespace utsuroi
