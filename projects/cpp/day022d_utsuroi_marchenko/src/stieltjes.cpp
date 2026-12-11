#include "stieltjes.hpp"

#include <algorithm>
#include <cmath>
#include <complex>

namespace utsuroi {

double silverstein_density_at(
    double x,
    double c,
    const std::vector<double>& pop_vals,
    const std::vector<double>& pop_weights,
    double eps) {
    const std::complex<double> z(x, eps);
    std::complex<double> m_bar(0.0, 1.0);
    const double max_norm = 2.0 / eps;

    auto eval_F = [&](const std::complex<double>& mb) -> std::complex<double> {
        std::complex<double> st(0.0, 0.0);
        for (std::size_t j = 0; j < pop_vals.size(); ++j) {
            double t = pop_vals[j];
            st += (pop_weights[j] * t) / (1.0 + t * mb);
        }
        return (-1.0 / mb) + c * st - z;
    };

    for (int iter = 0; iter < 150; ++iter) {
        std::complex<double> sum_term(0.0, 0.0);
        std::complex<double> dsum_dm(0.0, 0.0);
        for (std::size_t j = 0; j < pop_vals.size(); ++j) {
            double t = pop_vals[j];
            double w = pop_weights[j];
            std::complex<double> denom = 1.0 + t * m_bar;
            sum_term += (w * t) / denom;
            dsum_dm -= (w * t * t) / (denom * denom);
        }

        // F(m_bar) = -1/m_bar + c * sum_term - z = 0
        std::complex<double> F = (-1.0 / m_bar) + c * sum_term - z;
        std::complex<double> dF = (1.0 / (m_bar * m_bar)) + c * dsum_dm;

        double absF = std::abs(F);
        if (absF < 1e-12) break;

        bool accept_newton = false;
        std::complex<double> cand(0.0, 0.0);
        if (std::abs(dF) > 1e-14) {
            cand = m_bar - (F / dF);
            if (std::isfinite(cand.real()) && std::isfinite(cand.imag()) &&
                cand.imag() > 0.0 && std::abs(cand) <= max_norm) {
                if (std::abs(eval_F(cand)) < absF) {
                    accept_newton = true;
                }
            }
        }
        if (accept_newton) {
            m_bar = cand;
        } else {
            // Damped Silverstein contraction fixed-point step keeping Im(m_bar) > 0
            std::complex<double> fp = -1.0 / (z - c * sum_term);
            m_bar = 0.5 * m_bar + 0.5 * fp;
        }
    }

    // Companion relation: m_bar = -(1-c)/z + c*m => m = (m_bar + (1-c)/z)/c
    std::complex<double> m_z = (m_bar + (1.0 - c) / z) / c;
    double dens = m_z.imag() / 3.14159265358979323846;
    return dens > 0.0 ? dens : 0.0;
}

double silverstein_l1_distance(
    const std::vector<double>& sorted_sample_eigs,
    double c,
    const std::vector<double>& pop_vals,
    const std::vector<double>& pop_weights,
    double x_min,
    double x_max,
    int num_bins,
    double eps) {
    if (sorted_sample_eigs.empty() || x_max <= x_min || num_bins <= 0) return 0.0;
    double dx = (x_max - x_min) / static_cast<double>(num_bins);
    std::vector<int> counts(num_bins, 0);
    for (double v : sorted_sample_eigs) {
        if (v >= x_min && v < x_max) {
            int b = static_cast<int>((v - x_min) / dx);
            if (b >= 0 && b < num_bins) {
                counts[b] += 1;
            }
        }
    }
    double n_tot = static_cast<double>(sorted_sample_eigs.size());
    double l1 = 0.0;
    for (int b = 0; b < num_bins; ++b) {
        double emp_dens = static_cast<double>(counts[b]) / (n_tot * dx);
        double x_mid = x_min + (static_cast<double>(b) + 0.5) * dx;
        double theo_dens = silverstein_density_at(x_mid, c, pop_vals, pop_weights, eps);
        l1 += std::fabs(emp_dens - theo_dens) * dx;
    }
    return l1;
}

}  // namespace utsuroi
