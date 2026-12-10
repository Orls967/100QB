#include "metrics.hpp"

#include <cmath>

namespace eunomia {

double mean_vec(const std::vector<double>& v) {
    if (v.empty()) return 0.0;
    double s = 0.0;
    for (double x : v) s += x;
    return s / static_cast<double>(v.size());
}

double std_vec(const std::vector<double>& v) {
    if (v.size() < 2) return 0.0;
    const double mu = mean_vec(v);
    double sq = 0.0;
    for (double x : v) {
        const double d = x - mu;
        sq += d * d;
    }
    return std::sqrt(sq / static_cast<double>(v.size() - 1));
}

double se_vec(const std::vector<double>& v) {
    if (v.empty()) return 0.0;
    return std_vec(v) / std::sqrt(static_cast<double>(v.size()));
}

StatTest paired_t_test(const std::vector<double>& a, const std::vector<double>& b) {
    StatTest res;
    const size_t n = a.size();
    if (n < 2 || n != b.size()) return res;
    std::vector<double> diff(n);
    for (size_t i = 0; i < n; ++i) {
        diff[i] = a[i] - b[i];
    }
    return one_sample_t_test(diff, 0.0);
}

StatTest one_sample_t_test(const std::vector<double>& a, double mu0) {
    StatTest res;
    const size_t n = a.size();
    if (n < 2) return res;
    double sum = 0.0;
    for (double x : a) sum += (x - mu0);
    const double mu = sum / static_cast<double>(n);
    double sq = 0.0;
    for (double x : a) {
        const double d = (x - mu0) - mu;
        sq += d * d;
    }
    const double sd = std::sqrt(sq / static_cast<double>(n - 1));
    const double se = sd / std::sqrt(static_cast<double>(n));
    res.mean_diff = mu;
    res.se = se;
    res.t_stat = (se > 0.0) ? (mu / se) : 0.0;
    res.cohen_d = (sd > 0.0) ? (mu / sd) : 0.0;
    return res;
}

double ols_slope_loglog(const std::vector<double>& xs, const std::vector<double>& ys) {
    const size_t n = xs.size();
    if (n < 2 || n != ys.size()) return 0.0;
    double sx = 0.0;
    double sy = 0.0;
    for (size_t i = 0; i < n; ++i) {
        sx += std::log(xs[i]);
        sy += std::log(ys[i]);
    }
    const double mx = sx / static_cast<double>(n);
    const double my = sy / static_cast<double>(n);
    double num = 0.0;
    double den = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double dx = std::log(xs[i]) - mx;
        const double dy = std::log(ys[i]) - my;
        num += dx * dy;
        den += dx * dx;
    }
    return (den > 0.0) ? (num / den) : 0.0;
}

}  // namespace eunomia
