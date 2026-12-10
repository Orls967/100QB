#include "gil_pelaez.hpp"
#include <algorithm>
#include <cmath>
#include <complex>
#include <mutex>

namespace symposion {

namespace detail {
static double g_gl64_x[64];
static double g_gl64_w[64];
static std::once_flag g_gl64_once;

static void init_gl64() {
    constexpr int N = 64;
    constexpr double kPi = 3.1415926535897932384626433832795;
    for (int i = 0; i < (N + 1) / 2; ++i) {
        double z = std::cos(kPi * (static_cast<double>(i) + 0.75) / (static_cast<double>(N) + 0.5));
        double pp = 0.0;
        for (int it = 0; it < 20; ++it) {
            double p1 = 1.0;
            double p2 = 0.0;
            for (int j = 1; j <= N; ++j) {
                const double p3 = p2;
                p2 = p1;
                p1 = ((2.0 * j - 1.0) * z * p2 - (j - 1.0) * p3) / static_cast<double>(j);
            }
            pp = static_cast<double>(N) * (z * p1 - p2) / (z * z - 1.0);
            const double dz = p1 / pp;
            z -= dz;
            if (std::abs(dz) < 1e-15) break;
        }
        g_gl64_x[i] = -z;
        g_gl64_x[N - 1 - i] = z;
        const double w = 2.0 / ((1.0 - z * z) * pp * pp);
        g_gl64_w[i] = w;
        g_gl64_w[N - 1 - i] = w;
    }
}

void get_gl64(const double*& nodes, const double*& weights) {
    std::call_once(g_gl64_once, init_gl64);
    nodes = g_gl64_x;
    weights = g_gl64_w;
}
} // namespace detail

double gp_integrate_0_inf(const HestonParams& p, double K, double T, bool is_p1) {
    const double F = forward_price(p, T);
    const double log_k_f = std::log(K / F);
    const std::complex<double> I(0.0, 1.0);

    auto integrand = [&](double u) -> double {
        if (u < 1e-12) u = 1e-12;
        const std::complex<double> arg = is_p1 ? std::complex<double>(u, -1.0) : std::complex<double>(u, 0.0);
        const std::complex<double> phi = char_func_log_fwd(p, T, arg);
        const std::complex<double> num = std::exp(-I * u * log_k_f) * phi;
        return (num / (I * u)).real();
    };

    // Composite Gauss-Legendre 64-pt panels covering [0, 800]
    static constexpr double bounds[] = {0.0, 2.0, 10.0, 40.0, 120.0, 400.0, 800.0};
    double integral = 0.0;
    for (int b = 0; b < 6; ++b) {
        integral += gl64_integrate(bounds[b], bounds[b + 1], integrand);
    }
    return integral;
}

double gp_price_option(const HestonParams& p, double K, double T, bool is_call) {
    constexpr double kInvPi = 0.31830988618379067153776752674503;
    const double F = forward_price(p, T);
    const double disc = std::exp(-p.r * T);

    const double p1 = 0.5 + kInvPi * gp_integrate_0_inf(p, K, T, true);
    const double p2 = 0.5 + kInvPi * gp_integrate_0_inf(p, K, T, false);

    const double call = std::max(0.0, disc * (F * p1 - K * p2));
    if (is_call) return call;
    return std::max(0.0, call - disc * (F - K));
}

} // namespace symposion
