#pragma once
#include <complex>
#include <string>
#include <vector>

namespace symposion {

struct HestonParams {
    std::string id;
    double S0 = 100.0;
    double r = 0.03;
    double q = 0.01;
    double kappa = 2.0;
    double theta = 0.04;
    double xi = 0.30;
    double rho = -0.7;
    double v0 = 0.06;
    bool is_placebo = false;
};

std::vector<HestonParams> get_parameter_sets(bool include_placebo = true);
double forward_price(const HestonParams& p, double T);
double fair_variance(const HestonParams& p, double T);
std::complex<double> char_func_log_fwd(const HestonParams& p, double T, std::complex<double> u);
std::complex<double> char_func_log_s(const HestonParams& p, double T, std::complex<double> u);
double kvar_from_cf(const HestonParams& p, double T);
void log_fwd_cumulants(const HestonParams& p, double T, double& c1, double& c2);

} // namespace symposion
