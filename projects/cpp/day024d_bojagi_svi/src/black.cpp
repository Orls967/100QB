#include "black.hpp"
#include "special.hpp"

#include <algorithm>
#include <cmath>

namespace bojagi {

double black_call_norm(double k, double w) noexcept {
    if (w <= 0.0) {
        const double diff = 1.0 - std::exp(k);
        return diff > 0.0 ? diff : 0.0;
    }
    const double sw = std::sqrt(w);
    const double dp = -k / sw + 0.5 * sw;
    const double dm = dp - sw;
    const double ndp = norm_cdf(dp);
    const double ndm = norm_cdf(dm);
    if (ndm == 0.0) return ndp;
    const double c = ndp - std::exp(k) * ndm;
    return c > 0.0 ? c : 0.0;
}

double black_put_norm(double k, double w) noexcept {
    if (w <= 0.0) {
        const double diff = std::exp(k) - 1.0;
        return diff > 0.0 ? diff : 0.0;
    }
    const double sw = std::sqrt(w);
    const double dp = -k / sw + 0.5 * sw;
    const double dm = dp - sw;
    const double nmdm = norm_cdf(-dm);
    const double nmdp = norm_cdf(-dp);
    if (nmdm == 0.0) return 0.0;
    const double p = std::exp(k) * nmdm - nmdp;
    return p > 0.0 ? p : 0.0;
}

double black_call_quad_simpson(double k, double w, int n_intervals) noexcept {
    if (w <= 0.0) return black_call_norm(k, w);
    if (n_intervals < 2) n_intervals = 2;
    if (n_intervals % 2 != 0) ++n_intervals;

    const double sw = std::sqrt(w);
    const double z0 = k / sw + 0.5 * sw;  // -d_-
    if (z0 > sw + 38.0) return 0.0;
    const double z_lo = std::max(z0, -12.0);
    const double z1 = std::max(z_lo, sw) + 12.0;
    const double h = (z1 - z_lo) / static_cast<double>(n_intervals);

    auto integrand = [k, sw](double z) noexcept -> double {
        const double u = z - sw;
        return std::exp(-0.5 * u * u) - std::exp(k - 0.5 * z * z);
    };

    double sum_odd = 0.0;
    double sum_even = 0.0;
    for (int i = 1; i < n_intervals; ++i) {
        const double z = z_lo + h * static_cast<double>(i);
        const double v = integrand(z);
        if (i & 1) sum_odd += v;
        else sum_even += v;
    }
    const double start_v = integrand(z_lo);
    const double end_v = integrand(z1);
    const double integral = (start_v + end_v + 4.0 * sum_odd + 2.0 * sum_even) * (h / 3.0) * kInvSqrt2Pi;
    return integral > 0.0 ? integral : 0.0;
}

}  // namespace bojagi
