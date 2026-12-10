#pragma once

#include "matrix.hpp"

#include <vector>

namespace utsuroi {

// Engine 2: Cyclic Jacobi rotation for symmetric matrices (N <= 60 cross-check).
// Independent from Engine 1 (no eig_tridiag include).
void sym_eig_jacobi(const Mat& A, Mat& V, std::vector<double>& evals, int max_sweeps = 60);

}  // namespace utsuroi
