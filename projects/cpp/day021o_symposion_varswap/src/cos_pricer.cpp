#include "cos_pricer.hpp"
#include <algorithm>
#include <cmath>
#include <complex>

namespace symposion {

static double chi_k(double k_pi_over_ba, double a, double c, double d) {
    const double ang_d = k_pi_over_ba * (d - a);
    const double ang_c = k_pi_over_ba * (c - a);
    const double denom = 1.0 + k_pi_over_ba * k_pi_over_ba;
    const double ed = std::exp(d);
    const double ec = std::exp(c);
    return (std::cos(ang_d) * ed - std::cos(ang_c) * ec +
            k_pi_over_ba * (std::sin(ang_d) * ed - std::sin(ang_c) * ec)) /
           denom;
}

static double psi_k(int k, double k_pi_over_ba, double a, double c, double d) {
    if (k == 0) return d - c;
    return (std::sin(k_pi_over_ba * (d - a)) - std::sin(k_pi_over_ba * (c - a))) / k_pi_over_ba;
}

CosPlan make_cos_plan(const HestonParams& p, double T, int n_cos, double min_half_w, double L_trunc) {
    constexpr double kPi = 3.1415926535897932384626433832795;
    CosPlan plan;
    plan.p = p;
    plan.T = T;
    plan.F = forward_price(p, T);
    plan.disc = std::exp(-p.r * T);
    plan.n_cos = n_cos;

    double c1 = 0.0, c2 = 0.0;
    log_fwd_cumulants(p, T, c1, c2);
    const double s_c2 = std::sqrt(c2);
    const double half_w = std::max(L_trunc * s_c2, min_half_w);
    plan.a = c1 - half_w;
    plan.b = c1 + half_w;
    plan.inv_ba = 1.0 / (plan.b - plan.a);
    plan.d_u = kPi * plan.inv_ba;
    plan.phi_vk.resize(static_cast<size_t>(n_cos));

    const double c = plan.a;
    const double d = 0.0;
    if (c < d) {
        const double v0 = 2.0 * plan.inv_ba * (psi_k(0, 0.0, plan.a, c, d) - chi_k(0.0, plan.a, c, d));
        plan.phi_vk[0] = std::complex<double>(0.5 * v0, 0.0);
        for (int k = 1; k < n_cos; ++k) {
            const double u = static_cast<double>(k) * plan.d_u;
            const std::complex<double> phi = char_func_log_fwd(p, T, std::complex<double>(u, 0.0));
            const double vk = 2.0 * plan.inv_ba * (psi_k(k, u, plan.a, c, d) - chi_k(u, plan.a, c, d));
            plan.phi_vk[static_cast<size_t>(k)] = phi * vk;
        }
    }
    return plan;
}

double cos_price_with_plan(const CosPlan& plan, double K, bool is_call) {
    const double x = std::log(plan.F / K);
    const double shift = x - plan.a;
    const double step_re = std::cos(plan.d_u * shift);
    const double step_im = std::sin(plan.d_u * shift);

    double sum = plan.phi_vk[0].real();
    double cur_re = 1.0;
    double cur_im = 0.0;
    for (int k = 1; k < plan.n_cos; ++k) {
        const double next_re = cur_re * step_re - cur_im * step_im;
        const double next_im = cur_re * step_im + cur_im * step_re;
        cur_re = next_re;
        cur_im = next_im;
        const auto& pv = plan.phi_vk[static_cast<size_t>(k)];
        sum += pv.real() * cur_re - pv.imag() * cur_im;
    }

    const double put = std::max(0.0, K * plan.disc * sum);
    if (!is_call) return put;
    return std::max(0.0, put + plan.disc * (plan.F - K));
}

double cos_price_option(const HestonParams& p, double K, double T, bool is_call, int n_cos, double L_trunc) {
    const double F = forward_price(p, T);
    const double x = std::log(F / K);
    double c1 = 0.0, c2 = 0.0;
    log_fwd_cumulants(p, T, c1, c2);
    const double s_c2 = std::sqrt(c2);
    const double min_hw = std::abs(x) + 6.0 * s_c2;
    const CosPlan plan = make_cos_plan(p, T, n_cos, min_hw, L_trunc);
    return cos_price_with_plan(plan, K, is_call);
}

} // namespace symposion
