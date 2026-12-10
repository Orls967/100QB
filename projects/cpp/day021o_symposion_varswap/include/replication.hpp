#pragma once
#include "heston.hpp"

namespace symposion {

double replicate_varswap(
    const HestonParams& p,
    double T,
    double dK,
    double L,
    bool use_cos = true,
    bool put_only_symmetry = false
);

double predict_truncation_bias(const HestonParams& p, double T, double L, bool use_cos = true);
double predict_bs_discretization_bias(const HestonParams& p, double T, double dK, double L);

} // namespace symposion
