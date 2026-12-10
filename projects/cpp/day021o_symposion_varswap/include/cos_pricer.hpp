#pragma once
#include "heston.hpp"
#include <complex>
#include <vector>

namespace symposion {

struct CosPlan {
    HestonParams p;
    double T = 0.0;
    double F = 0.0;
    double disc = 0.0;
    double a = 0.0;
    double b = 0.0;
    double inv_ba = 0.0;
    double d_u = 0.0;
    int n_cos = 1024;
    std::vector<std::complex<double>> phi_vk; // precomputed phi(u_k) * V_k
};

CosPlan make_cos_plan(const HestonParams& p, double T, int n_cos = 2048, double min_half_w = 6.0, double L_trunc = 20.0);
double cos_price_with_plan(const CosPlan& plan, double K, bool is_call);
double cos_price_option(const HestonParams& p, double K, double T, bool is_call, int n_cos = 2048, double L_trunc = 20.0);

} // namespace symposion
