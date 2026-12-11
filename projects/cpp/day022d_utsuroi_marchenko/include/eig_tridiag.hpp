#pragma once

#include "matrix.hpp"

#include <vector>

namespace utsuroi {

struct EigWorkspace {
    std::vector<double> d;
    std::vector<double> e;
    std::vector<double> g;
    void reserve_for(int n) {
        if (static_cast<int>(d.size()) < n) d.resize(n, 0.0);
        if (static_cast<int>(e.size()) < n) e.resize(n, 0.0);
        if (static_cast<int>(g.size()) < n) g.resize(n, 0.0);
    }
};

// Engine 1: Householder tridiagonalization + implicit QL.
// Sorts eigenvalues ascending in evals[0..N-1]; columns of V are eigenvectors.
void sym_eig_tridiag(const Mat& A, Mat& V, std::vector<double>& evals, EigWorkspace& ws);

}  // namespace utsuroi
