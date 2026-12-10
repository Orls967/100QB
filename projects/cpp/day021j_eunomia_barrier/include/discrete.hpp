#pragma once

#include "analytic.hpp"

#include <cstdint>
#include <vector>

namespace eunomia {

struct QuadratureWorkspace {
    std::vector<double> x;
    std::vector<double> weights;
    std::vector<double> v_cur;
    std::vector<double> v_next;
    std::vector<double> kernel;

    void reserve(int nx) {
        const size_t n = static_cast<size_t>(nx);
        x.reserve(n);
        weights.reserve(n);
        v_cur.reserve(n);
        v_next.reserve(n);
        kernel.reserve(2 * n);
    }
};

double discrete_quadrature(const BarrierParams& p, int m, int nx, QuadratureWorkspace& ws);
double discrete_crr_binomial(const BarrierParams& p, int m, int steps_per_interval);

struct MCResult {
    double mean = 0.0;
    double se = 0.0;
    double std_dev = 0.0;
    std::vector<double> rep_means;
};

double discrete_mc_single_rep(const BarrierParams& p,
                              int m,
                              int M_pairs,
                              uint64_t rep_seed,
                              double beta_cv,
                              double c_bs);

MCResult discrete_mc_replicated(const BarrierParams& p,
                                int m,
                                int R,
                                int M_pairs,
                                uint64_t base_seed,
                                uint64_t cell_id,
                                double beta_cv);

}  // namespace eunomia
