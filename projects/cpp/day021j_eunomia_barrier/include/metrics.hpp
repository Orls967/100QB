#pragma once

#include <vector>

namespace eunomia {

struct StatTest {
    double mean_diff = 0.0;
    double se = 0.0;
    double t_stat = 0.0;
    double cohen_d = 0.0;
};

double mean_vec(const std::vector<double>& v);
double std_vec(const std::vector<double>& v);
double se_vec(const std::vector<double>& v);

StatTest paired_t_test(const std::vector<double>& a, const std::vector<double>& b);
StatTest one_sample_t_test(const std::vector<double>& a, double mu0);
double ols_slope_loglog(const std::vector<double>& xs, const std::vector<double>& ys);

}  // namespace eunomia
