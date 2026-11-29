#include "stats.hpp"
#include "config.hpp"
#include <algorithm>
#include <cmath>

namespace fed {

double quantile(std::vector<double> vals, double q) {
    if (vals.empty()) return 0.0;
    std::sort(vals.begin(), vals.end());
    double pos = q * static_cast<double>(vals.size() - 1);
    size_t lo = static_cast<size_t>(std::floor(pos));
    size_t hi = static_cast<size_t>(std::ceil(pos));
    double frac = pos - static_cast<double>(lo);
    return vals[lo] * (1.0 - frac) + vals[hi] * frac;
}

SummaryStats compute_summary(const std::vector<double>& vals) {
    SummaryStats s;
    if (vals.empty()) return s;
    double sum = 0.0;
    s.min_val = vals[0];
    s.max_val = vals[0];
    for (double v : vals) {
        sum += v;
        if (v < s.min_val) s.min_val = v;
        if (v > s.max_val) s.max_val = v;
    }
    double n = static_cast<double>(vals.size());
    s.mean = sum / n;
    double sq = 0.0;
    for (double v : vals) {
        double d = v - s.mean;
        sq += d * d;
    }
    s.stddev = (vals.size() > 1) ? std::sqrt(sq / (n - 1.0)) : 0.0;
    double se = s.stddev / std::sqrt(n);
    s.ci95_lo = s.mean - 1.96 * se;
    s.ci95_hi = s.mean + 1.96 * se;

    s.median = quantile(vals, 0.5);
    std::vector<double> devs;
    devs.reserve(vals.size());
    for (double v : vals) {
        devs.push_back(std::fabs(v - s.median));
    }
    s.mad = quantile(devs, 0.5);
    return s;
}

SummaryStats compute_summary_fp(const std::vector<int64_t>& vals_fp) {
    std::vector<double> d;
    d.reserve(vals_fp.size());
    for (int64_t v : vals_fp) {
        d.push_back(static_cast<double>(v) / static_cast<double>(FP_SCALE));
    }
    return compute_summary(d);
}

} // namespace fed
