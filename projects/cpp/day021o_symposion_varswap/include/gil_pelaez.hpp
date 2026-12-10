#pragma once
#include "heston.hpp"

namespace symposion {

double gp_price_option(const HestonParams& p, double K, double T, bool is_call);
double gp_integrate_0_inf(const HestonParams& p, double K, double T, bool is_p1);

// Generic 64-point Gauss-Legendre quadrature on [a, b]
template <typename Func>
double gl64_integrate(double a, double b, Func&& f);

namespace detail {
void get_gl64(const double*& nodes, const double*& weights);
}

template <typename Func>
double gl64_integrate(double a, double b, Func&& f) {
    const double* x = nullptr;
    const double* w = nullptr;
    detail::get_gl64(x, w);
    const double mid = 0.5 * (a + b);
    const double half = 0.5 * (b - a);
    double sum = 0.0;
    for (int i = 0; i < 64; ++i) {
        sum += w[i] * f(mid + half * x[i]);
    }
    return half * sum;
}

} // namespace symposion
