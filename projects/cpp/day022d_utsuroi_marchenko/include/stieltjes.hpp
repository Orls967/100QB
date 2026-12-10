#pragma once

#include <vector>

namespace utsuroi {

// Engine 4: Silverstein fixed-point / Newton Stieltjes transform for discrete population spectrum.
// Independent from Engine 1, 2, and 3 (no eig_tridiag or theory includes).

double silverstein_density_at(
    double x,
    double c,
    const std::vector<double>& pop_vals,
    const std::vector<double>& pop_weights,
    double eps = 1e-3);

double silverstein_l1_distance(
    const std::vector<double>& sorted_sample_eigs,
    double c,
    const std::vector<double>& pop_vals,
    const std::vector<double>& pop_weights,
    double x_min,
    double x_max,
    int num_bins = 80,
    double eps = 1e-3);

}  // namespace utsuroi
