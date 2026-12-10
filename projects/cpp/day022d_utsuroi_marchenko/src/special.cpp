#include "special.hpp"

#include <cmath>

namespace utsuroi {

double normal_cdf(double x) {
    return 0.5 * std::erfc(-x * 0.70710678118654752440);
}

double inv_normal_cdf(double p) {
    if (p <= 0.0) return -1e300;
    if (p >= 1.0) return 1e300;

    static constexpr double a1 = -3.969683028665376e+01;
    static constexpr double a2 =  2.209460984245205e+02;
    static constexpr double a3 = -2.759285104469687e+02;
    static constexpr double a4 =  1.383577518672690e+02;
    static constexpr double a5 = -3.066479806614716e+01;
    static constexpr double a6 =  2.506628277459239e+00;

    static constexpr double b1 = -5.447609879822406e+01;
    static constexpr double b2 =  1.615858368580409e+02;
    static constexpr double b3 = -1.556989798598866e+02;
    static constexpr double b4 =  6.680131188771972e+01;
    static constexpr double b5 = -1.328068155288572e+01;

    static constexpr double c1 = -7.784894002430293e-03;
    static constexpr double c2 = -3.223964580411365e-01;
    static constexpr double c3 = -2.400758277161838e+00;
    static constexpr double c4 = -2.549732539343734e+00;
    static constexpr double c5 =  4.374664141464968e+00;
    static constexpr double c6 =  2.938163982698783e+00;

    static constexpr double d1 =  7.784695709041462e-03;
    static constexpr double d2 =  3.224671290700398e-01;
    static constexpr double d3 =  2.445134137142996e+00;
    static constexpr double d4 =  3.754408661907416e+00;

    static constexpr double p_low = 0.02425;
    static constexpr double p_high = 1.0 - p_low;

    double x = 0.0;
    if (p < p_low) {
        double q = std::sqrt(-2.0 * std::log(p));
        x = (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
            ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
    } else if (p <= p_high) {
        double q = p - 0.5;
        double r = q * q;
        x = (((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q /
            (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
    } else {
        double q = std::sqrt(-2.0 * std::log(1.0 - p));
        x = -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
             ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
    }

    // Two Halley refinement steps for full double precision
    for (int iter = 0; iter < 2; ++iter) {
        double err = normal_cdf(x) - p;
        double pdf = 0.39894228040143267794 * std::exp(-0.5 * x * x);
        double u = err / pdf;
        x -= u / (1.0 + 0.5 * x * u);
    }
    return x;
}

double sample_normal_bm(Xoshiro256PP& rng) {
    double u1 = rng.uniform_u01();
    if (u1 < 1e-15) u1 = 1e-15;
    double u2 = rng.uniform_u01();
    return std::sqrt(-2.0 * std::log(u1)) * std::cos(6.28318530717958647692 * u2);
}

double sample_gamma_mt(Xoshiro256PP& rng, double shape, double scale) {
    if (shape < 1.0) {
        double u = rng.uniform_u01();
        if (u < 1e-15) u = 1e-15;
        return sample_gamma_mt(rng, shape + 1.0, scale) * std::pow(u, 1.0 / shape);
    }
    const double d = shape - 1.0 / 3.0;
    const double c = 1.0 / std::sqrt(9.0 * d);
    for (int iter = 0; iter < 1000; ++iter) {
        double x = 0.0;
        double v = 0.0;
        do {
            x = sample_normal_bm(rng);
            v = 1.0 + c * x;
        } while (v <= 0.0);
        v = v * v * v;
        double u = rng.uniform_u01();
        if (u < 1.0 - 0.0331 * x * x * x * x) {
            return d * v * scale;
        }
        if (std::log(u < 1e-15 ? 1e-15 : u) < 0.5 * x * x + d * (1.0 - v + std::log(v))) {
            return d * v * scale;
        }
    }
    return d * scale;
}

double sample_student_t_unit(Xoshiro256PP& rng, double nu) {
    double z = sample_normal_bm(rng);
    double chi2 = sample_gamma_mt(rng, 0.5 * nu, 2.0);
    double scale = std::sqrt((nu - 2.0) / chi2);
    return z * scale;
}

}  // namespace utsuroi
