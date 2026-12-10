#include "replication.hpp"
#include "cos_pricer.hpp"
#include "gil_pelaez.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace symposion {

static double price_dispatch_plan(const CosPlan* plan, const HestonParams& p, double K, double T, bool is_call, bool use_cos, bool put_only_symmetry) {
    auto raw_price = [&](bool call_flag) {
        return (use_cos && plan) ? cos_price_with_plan(*plan, K, call_flag) : gp_price_option(p, K, T, call_flag);
    };
    if (!put_only_symmetry) {
        return raw_price(is_call);
    }
    const double put = raw_price(false);
    if (!is_call) return put;
    const double F = forward_price(p, T);
    return std::max(0.0, put + std::exp(-p.r * T) * (F - K));
}

static double integrate_trapezoid_side(
    const CosPlan* plan,
    const HestonParams& p,
    double T,
    double K_start,
    double K_end,
    double dK,
    bool is_call,
    bool use_cos,
    bool put_only_symmetry
) {
    std::vector<double> ks;
    const int est = static_cast<int>((K_end - K_start) / dK) + 4;
    ks.reserve(static_cast<size_t>(std::max(4, est)));

    ks.push_back(K_start);
    if (!is_call) {
        const int max_m = static_cast<int>(std::floor((K_end - K_start) / dK));
        for (int m = max_m; m >= 1; --m) {
            const double k = K_end - static_cast<double>(m) * dK;
            if (k > K_start + 1e-12 && k < K_end - 1e-12) {
                ks.push_back(k);
            }
        }
    } else {
        const int max_m = static_cast<int>(std::floor((K_end - K_start) / dK));
        for (int m = 1; m <= max_m; ++m) {
            const double k = K_start + static_cast<double>(m) * dK;
            if (k > K_start + 1e-12 && k < K_end - 1e-12) {
                ks.push_back(k);
            }
        }
    }
    ks.push_back(K_end);

    double integral = 0.0;
    double prev_k = ks[0];
    double prev_f = price_dispatch_plan(plan, p, prev_k, T, is_call, use_cos, put_only_symmetry) / (prev_k * prev_k);
    for (size_t i = 1; i < ks.size(); ++i) {
        const double cur_k = ks[i];
        const double cur_f = price_dispatch_plan(plan, p, cur_k, T, is_call, use_cos, put_only_symmetry) / (cur_k * cur_k);
        integral += 0.5 * (prev_f + cur_f) * (cur_k - prev_k);
        prev_k = cur_k;
        prev_f = cur_f;
    }
    return integral;
}

double replicate_varswap(
    const HestonParams& p,
    double T,
    double dK,
    double L,
    bool use_cos,
    bool put_only_symmetry
) {
    const double F = forward_price(p, T);
    const double K_lo = F * std::exp(-L);
    const double K_hi = F * std::exp(L);
    double K0 = std::round(F / dK) * dK;
    if (K0 <= K_lo) K0 = K_lo + 0.5 * dK;
    if (K0 >= K_hi) K0 = K_hi - 0.5 * dK;

    CosPlan plan;
    const CosPlan* plan_ptr = nullptr;
    if (use_cos) {
        plan = make_cos_plan(p, T, 2048, std::max(6.0, L + 2.0), 20.0);
        plan_ptr = &plan;
    }

    const double put_int = integrate_trapezoid_side(plan_ptr, p, T, K_lo, K0, dK, false, use_cos, put_only_symmetry);
    const double call_int = integrate_trapezoid_side(plan_ptr, p, T, K0, K_hi, dK, true, use_cos, put_only_symmetry);

    const double fwd_corr = (2.0 / T) * (F / K0 - 1.0 - std::log(F / K0));
    return fwd_corr + (2.0 * std::exp(p.r * T) / T) * (put_int + call_int);
}

double predict_truncation_bias(const HestonParams& p, double T, double L, bool use_cos) {
    const double F = forward_price(p, T);
    const double x_lim = 8.0;
    if (L >= x_lim) return 0.0;

    CosPlan plan;
    if (use_cos) {
        plan = make_cos_plan(p, T, 2048, x_lim + 2.0, 20.0);
    }

    auto left_integrand = [&](double x) -> double {
        const double K = F * std::exp(x);
        const double put = use_cos ? cos_price_with_plan(plan, K, false) : gp_price_option(p, K, T, false);
        return put / K;
    };
    auto right_integrand = [&](double x) -> double {
        const double K = F * std::exp(x);
        const double call = use_cos ? cos_price_with_plan(plan, K, true) : gp_price_option(p, K, T, true);
        return call / K;
    };

    const double left_tail = gl64_integrate(-x_lim, -L, left_integrand);
    const double right_tail = gl64_integrate(L, x_lim, right_integrand);
    return -(2.0 * std::exp(p.r * T) / T) * (left_tail + right_tail);
}

double predict_bs_discretization_bias(const HestonParams& p, double T, double dK, double L) {
    // Euler-Maclaurin O(dK^2) discretization bias: P'(K0) - C'(K0) = +e^{-rT}
    const double F = forward_price(p, T);
    const double K0 = std::round(F / dK) * dK;
    const double g_jump = 1.0 / (K0 * K0) - 2.0 * (K0 - F) / (K0 * K0 * K0);
    const double disc_em = (dK * dK / (6.0 * T)) * g_jump;
    const double trunc = predict_truncation_bias(p, T, L, true);
    return disc_em + trunc;
}

} // namespace symposion
