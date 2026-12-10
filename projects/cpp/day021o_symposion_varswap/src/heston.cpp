#include "heston.hpp"
#include <cmath>

namespace symposion {

std::vector<HestonParams> get_parameter_sets(bool include_placebo) {
    std::vector<HestonParams> sets = {
        {"P1", 100.0, 0.03, 0.01, 2.0, 0.04, 0.30, -0.7, 0.06, false},
        {"P2", 100.0, 0.03, 0.01, 2.0, 0.04, 0.80, -0.7, 0.06, false},
        {"P3", 100.0, 0.03, 0.01, 0.5, 0.04, 0.40, -0.7, 0.06, false},
        {"P4", 100.0, 0.03, 0.01, 2.0, 0.04, 0.30,  0.0, 0.06, false},
        {"P5", 100.0, 0.03, 0.01, 2.0, 0.04, 0.30, -0.7, 0.02, false},
    };
    if (include_placebo) {
        sets.push_back({"P0", 100.0, 0.03, 0.01, 2.0, 0.04, 0.00, 0.0, 0.04, true});
    }
    return sets;
}

double forward_price(const HestonParams& p, double T) {
    return p.S0 * std::exp((p.r - p.q) * T);
}

double fair_variance(const HestonParams& p, double T) {
    if (p.xi == 0.0 && std::abs(p.v0 - p.theta) < 1e-15) {
        return p.v0;
    }
    const double x = p.kappa * T;
    double factor = 0.0;
    if (std::abs(x) < 1e-7) {
        factor = 1.0 - 0.5 * x + (x * x) / 6.0;
    } else {
        factor = (1.0 - std::exp(-x)) / x;
    }
    return p.theta + (p.v0 - p.theta) * factor;
}

std::complex<double> char_func_log_fwd(const HestonParams& p, double T, std::complex<double> u) {
    using cd = std::complex<double>;
    const cd I(0.0, 1.0);
    if (p.xi <= 1e-15) {
        const double var_int = fair_variance(p, T) * T;
        return std::exp(-0.5 * var_int * (u * u + I * u));
    }
    const double xi2 = p.xi * p.xi;
    const cd alpha = -0.5 * u * (u + I);
    const cd beta = p.kappa - I * (p.rho * p.xi) * u;
    cd d = std::sqrt(beta * beta - 2.0 * alpha * xi2);
    if (d.real() < 0.0) d = -d;

    // Albrecher (2007) "little trap" formulation
    const cd g = (beta - d) / (beta + d);
    const cd exp_dT = std::exp(-d * T);
    const cd C = (p.kappa * p.theta / xi2) *
                 ((beta - d) * T - 2.0 * std::log((1.0 - g * exp_dT) / (1.0 - g)));
    const cd D = ((beta - d) / xi2) * ((1.0 - exp_dT) / (1.0 - g * exp_dT));
    return std::exp(C + D * p.v0);
}

std::complex<double> char_func_log_s(const HestonParams& p, double T, std::complex<double> u) {
    const std::complex<double> I(0.0, 1.0);
    return std::exp(I * u * ((p.r - p.q) * T)) * char_func_log_fwd(p, T, u);
}

double kvar_from_cf(const HestonParams& p, double T) {
    // E[ln(S_T/S0)] = -i * d/du log(phi_log_s(u)) |_{u=0}
    // Using 4th-order central finite difference on Im(log(phi_log_s(u)))
    const double h = 1e-3;
    auto im_log_phi = [&](double u) {
        return std::log(char_func_log_s(p, T, std::complex<double>(u, 0.0))).imag();
    };
    const double d1 = (-im_log_phi(2.0 * h) + 8.0 * im_log_phi(h) - 8.0 * im_log_phi(-h) + im_log_phi(-2.0 * h)) / (12.0 * h);
    return (2.0 / T) * ((p.r - p.q) * T - d1);
}

void log_fwd_cumulants(const HestonParams& p, double T, double& c1, double& c2) {
    const double kvar = fair_variance(p, T);
    c1 = -0.5 * kvar * T;
    // Exact variance of log(S_T/F) under Heston (or safe upper bound from finite diff)
    const double h = 1e-3;
    auto re_log_phi = [&](double u) {
        return std::log(char_func_log_fwd(p, T, std::complex<double>(u, 0.0))).real();
    };
    c2 = -(re_log_phi(h) - 2.0 * re_log_phi(0.0) + re_log_phi(-h)) / (h * h);
    if (c2 < kvar * T) c2 = kvar * T;
}

} // namespace symposion
