#pragma once
#include <cstdint>
#include <vector>

namespace fed {

struct SummaryStats {
    double mean = 0.0;
    double median = 0.0;
    double mad = 0.0;
    double stddev = 0.0;
    double ci95_lo = 0.0;
    double ci95_hi = 0.0;
    double min_val = 0.0;
    double max_val = 0.0;
};

SummaryStats compute_summary(const std::vector<double>& vals);
SummaryStats compute_summary_fp(const std::vector<int64_t>& vals_fp);
double quantile(std::vector<double> vals, double q);

} // namespace fed
