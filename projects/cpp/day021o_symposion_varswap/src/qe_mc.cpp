#include "qe_mc.hpp"
#include "special.hpp"
#include <cmath>

namespace symposion {

double qe_single_path_var(const HestonParams& p, double T, int n_steps, Xoshiro256PP& rng) {
    const double dt = T / static_cast<double>(n_steps);
    if (p.xi <= 1e-15 && std::abs(p.v0 - p.theta) < 1e-15) {
        return p.v0;
    }

    const double exp_k = std::exp(-p.kappa * dt);
    const double one_m_exp = 1.0 - exp_k;
    const double xi2 = p.xi * p.xi;
    const double c1 = (xi2 * exp_k / p.kappa) * one_m_exp;
    const double c2 = (p.theta * xi2 / (2.0 * p.kappa)) * one_m_exp * one_m_exp;
    constexpr double psi_c = 1.5;

    double v = p.v0;
    double sum_v = 0.5 * v;
    for (int step = 0; step < n_steps; ++step) {
        if (p.xi <= 1e-15) {
            v = p.theta + (v - p.theta) * exp_k;
        } else {
            const double m = p.theta + (v - p.theta) * exp_k;
            const double s2 = v * c1 + c2;
            const double psi = s2 / (m * m);
            if (psi <= psi_c) {
                const double inv_psi = 1.0 / psi;
                const double b2 = 2.0 * inv_psi - 1.0 + std::sqrt(2.0 * inv_psi * (2.0 * inv_psi - 1.0));
                const double a = m / (1.0 + b2);
                const double z = rng.normal01();
                const double sb = std::sqrt(b2) + z;
                v = a * sb * sb;
            } else {
                const double p_zero = (psi - 1.0) / (psi + 1.0);
                const double beta = (1.0 - p_zero) / m;
                const double u = rng.uniform01();
                if (u <= p_zero) {
                    v = 0.0;
                } else {
                    v = std::log((1.0 - p_zero) / (1.0 - u)) / beta;
                }
            }
        }
        if (step < n_steps - 1) {
            sum_v += v;
        } else {
            sum_v += 0.5 * v;
        }
    }
    return (sum_v * dt) / T;
}

QEMCResult run_qe_mc(const HestonParams& p, double T, int R, int M, int n_steps, uint64_t seed) {
    const double kvar = fair_variance(p, T);

    // Welford across R replications
    double mean = 0.0;
    double m2 = 0.0;
    for (int r = 0; r < R; ++r) {
        Xoshiro256PP rng(derive_seed(seed, static_cast<uint64_t>(r) + 1ULL));
        double rep_sum = 0.0;
        for (int m = 0; m < M; ++m) {
            rep_sum += qe_single_path_var(p, T, n_steps, rng);
        }
        const double rep_mean = rep_sum / static_cast<double>(M);
        const double delta = rep_mean - mean;
        mean += delta / static_cast<double>(r + 1);
        const double delta2 = rep_mean - mean;
        m2 += delta * delta2;
    }

    QEMCResult res;
    res.mean = mean;
    if (R > 1) {
        const double var_rep = m2 / static_cast<double>(R - 1);
        const double sd_rep = std::sqrt(var_rep);
        res.se = sd_rep / std::sqrt(static_cast<double>(R));
        if (res.se > 0.0) {
            res.t_stat = (res.mean - kvar) / res.se;
        }
        if (sd_rep > 0.0) {
            res.cohen_d = (res.mean - kvar) / sd_rep;
        }
    }
    return res;
}

} // namespace symposion
