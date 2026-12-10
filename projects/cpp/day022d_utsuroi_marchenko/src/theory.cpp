#include "theory.hpp"

#include <algorithm>
#include <cmath>

namespace utsuroi {

double mp_edge_lower(double c) {
    double s = 1.0 - std::sqrt(c);
    return s * s;
}

double mp_edge_upper(double c) {
    double s = 1.0 + std::sqrt(c);
    return s * s;
}

double mp_density(double x, double c) {
    double a = mp_edge_lower(c);
    double b = mp_edge_upper(c);
    if (x <= a || x >= b || x <= 0.0) return 0.0;
    return std::sqrt((b - x) * (x - a)) / (2.0 * 3.14159265358979323846 * c * x);
}

// Gauss-Chebyshev type 2 quadrature on [a, b] eliminates endpoint sqrt singularities!
// With x = 0.5*(a+b) + 0.5*(b-a)*cos(theta), dx = 0.5*(b-a)*sin(theta) dtheta,
// sqrt((b-x)(x-a)) = 0.5*(b-a)*sin(theta), so the integrand becomes smooth!
double mp_cdf(double x, double c, int quad_steps) {
    double a = mp_edge_lower(c);
    double b = mp_edge_upper(c);
    if (x <= a) return 0.0;
    if (x >= b) return 1.0;

    double half = 0.5 * (b - a);
    double mid = 0.5 * (a + b);
    double u = (x - mid) / half;
    if (u <= -1.0) return 0.0;
    if (u >= 1.0) return 1.0;
    double theta_x = std::acos(u);  // in (0, pi), x corresponds to theta_x, a to pi, b to 0

    // Integrate from theta = pi down to theta_x
    double dtheta = (3.14159265358979323846 - theta_x) / static_cast<double>(quad_steps);
    double sum = 0.0;
    for (int i = 0; i <= quad_steps; ++i) {
        double th = theta_x + dtheta * static_cast<double>(i);
        double xi = mid + half * std::cos(th);
        double sin_th = std::sin(th);
        double integrand = (half * half * sin_th * sin_th) / (2.0 * 3.14159265358979323846 * c * xi);
        double w = (i == 0 || i == quad_steps) ? 0.5 : 1.0;
        sum += w * integrand;
    }
    return std::max(0.0, std::min(1.0, sum * dtheta));
}

void mp_moments_quad(double c, int quad_steps, double& m0_out, double& m1_out, double& m2_out) {
    double a = mp_edge_lower(c);
    double b = mp_edge_upper(c);
    double half = 0.5 * (b - a);
    double mid = 0.5 * (a + b);
    double dtheta = 3.14159265358979323846 / static_cast<double>(quad_steps);

    double s0 = 0.0, s1 = 0.0, s2 = 0.0;
    for (int i = 0; i <= quad_steps; ++i) {
        double th = dtheta * static_cast<double>(i);
        double xi = mid + half * std::cos(th);
        double sin_th = std::sin(th);
        double dens_dx = (half * half * sin_th * sin_th) / (2.0 * 3.14159265358979323846 * c * xi);
        double w = (i == 0 || i == quad_steps) ? 0.5 : 1.0;
        s0 += w * dens_dx;
        s1 += w * dens_dx * xi;
        s2 += w * dens_dx * xi * xi;
    }
    m0_out = s0 * dtheta;
    m1_out = s1 * dtheta;
    m2_out = s2 * dtheta;
}

double bbp_threshold(double c) {
    return 1.0 + std::sqrt(c);
}

double spike_sample_eig(double ell, double c) {
    if (ell <= bbp_threshold(c)) return mp_edge_upper(c);
    return ell * (1.0 + c / (ell - 1.0));
}

double spike_inverse_ell(double lam, double c) {
    double b = mp_edge_upper(c);
    if (lam <= b) return 1.0;
    double term = lam + 1.0 - c;
    double disc = term * term - 4.0 * lam;
    if (disc < 0.0) disc = 0.0;
    return 0.5 * (term + std::sqrt(disc));
}

double spike_overlap_sq(double ell, double c) {
    if (ell <= bbp_threshold(c)) return 0.0;
    double d = ell - 1.0;
    double num = 1.0 - c / (d * d);
    double den = 1.0 + c / d;
    return std::max(0.0, num / den);
}

double spike_clt_t_var(double ell, double c) {
    if (ell <= bbp_threshold(c)) return 0.0;
    double d = ell - 1.0;
    return 2.0 * ell * ell * (1.0 - c / (d * d));
}

double tw_mu_nt(int N, int T) {
    double s = std::sqrt(static_cast<double>(T)) + std::sqrt(static_cast<double>(N));
    return (s * s) / static_cast<double>(T);
}

double tw_sigma_nt(int N, int T) {
    double rtT = std::sqrt(static_cast<double>(T));
    double rtN = std::sqrt(static_cast<double>(N));
    double sum_rt = rtT + rtN;
    double inv_sum = 1.0 / rtT + 1.0 / rtN;
    return (1.0 / static_cast<double>(T)) * sum_rt * std::cbrt(inv_sum);
}

double gmv_null_expected_rr(int N, int T) {
    return static_cast<double>(T - 2) / static_cast<double>(T - N - 1);
}

}  // namespace utsuroi
