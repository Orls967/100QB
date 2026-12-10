#include "special.hpp"
#include <algorithm>
#include <cmath>

namespace symposion {

static constexpr double kInvSqrt2Pi = 0.39894228040143267793994605993438;
static constexpr double kInvSqrt2 = 0.70710678118654752440084436210485;

double norm_pdf(double x) {
    return kInvSqrt2Pi * std::exp(-0.5 * x * x);
}

double norm_cdf(double x) {
    return 0.5 * std::erfc(-x * kInvSqrt2);
}

double inv_norm_cdf(double p) {
    if (p <= 0.0) return -1e300;
    if (p >= 1.0) return 1e300;
    if (p == 0.5) return 0.0;

    // Acklam rational approximation + one Halley refinement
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
        const double q = std::sqrt(-2.0 * std::log(p));
        x = (((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
            ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
    } else if (p <= p_high) {
        const double q = p - 0.5;
        const double r = q * q;
        x = (((((a1 * r + a2) * r + a3) * r + a4) * r + a5) * r + a6) * q /
            (((((b1 * r + b2) * r + b3) * r + b4) * r + b5) * r + 1.0);
    } else {
        const double q = std::sqrt(-2.0 * std::log(1.0 - p));
        x = -(((((c1 * q + c2) * q + c3) * q + c4) * q + c5) * q + c6) /
             ((((d1 * q + d2) * q + d3) * q + d4) * q + 1.0);
    }

    for (int it = 0; it < 2; ++it) {
        const double e = norm_cdf(x) - p;
        const double pdf = norm_pdf(x);
        if (pdf <= 0.0) break;
        const double u = e / pdf;
        x -= u / (1.0 + 0.5 * x * u);
    }
    return x;
}

double bs_call(double S0, double K, double r, double q, double sigma, double T) {
    const double disc_r = std::exp(-r * T);
    const double disc_q = std::exp(-q * T);
    if (sigma <= 0.0 || T <= 0.0) {
        return std::max(S0 * disc_q - K * disc_r, 0.0);
    }
    const double s_rt = sigma * std::sqrt(T);
    const double d1 = (std::log(S0 / K) + (r - q + 0.5 * sigma * sigma) * T) / s_rt;
    const double d2 = d1 - s_rt;
    return S0 * disc_q * norm_cdf(d1) - K * disc_r * norm_cdf(d2);
}

double bs_put(double S0, double K, double r, double q, double sigma, double T) {
    const double disc_r = std::exp(-r * T);
    const double disc_q = std::exp(-q * T);
    if (sigma <= 0.0 || T <= 0.0) {
        return std::max(K * disc_r - S0 * disc_q, 0.0);
    }
    const double s_rt = sigma * std::sqrt(T);
    const double d1 = (std::log(S0 / K) + (r - q + 0.5 * sigma * sigma) * T) / s_rt;
    const double d2 = d1 - s_rt;
    return K * disc_r * norm_cdf(-d2) - S0 * disc_q * norm_cdf(-d1);
}

double bs_vega(double S0, double K, double r, double q, double sigma, double T) {
    if (sigma <= 0.0 || T <= 0.0) return 0.0;
    const double s_rt = sigma * std::sqrt(T);
    const double d1 = (std::log(S0 / K) + (r - q + 0.5 * sigma * sigma) * T) / s_rt;
    return S0 * std::exp(-q * T) * norm_pdf(d1) * std::sqrt(T);
}

double implied_vol(double S0, double K, double r, double q, double T, double price, bool is_call) {
    auto f = [&](double sig) {
        return (is_call ? bs_call(S0, K, r, q, sig, T) : bs_put(S0, K, r, q, sig, T)) - price;
    };
    double lo = 1e-6, hi = 5.0;
    if (f(lo) > 0.0) return lo;
    if (f(hi) < 0.0) hi = 20.0;

    double x = 0.25;
    for (int it = 0; it < 30; ++it) {
        const double fx = f(x);
        if (std::abs(fx) < 1e-13) return x;
        if (fx < 0.0) lo = std::max(lo, x);
        else hi = std::min(hi, x);
        const double v = bs_vega(S0, K, r, q, x, T);
        if (v > 1e-12) {
            const double xnew = x - fx / v;
            if (xnew > lo && xnew < hi) {
                if (std::abs(xnew - x) < 1e-13) return xnew;
                x = xnew;
                continue;
            }
        }
        x = 0.5 * (lo + hi);
    }
    for (int it = 0; it < 80; ++it) {
        const double mid = 0.5 * (lo + hi);
        if (hi - lo < 1e-13) return mid;
        if (f(mid) < 0.0) lo = mid;
        else hi = mid;
    }
    return 0.5 * (lo + hi);
}

} // namespace symposion
