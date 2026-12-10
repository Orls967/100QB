#pragma once
#include "heston.hpp"
#include "rng.hpp"

namespace symposion {

struct QEMCResult {
    double mean = 0.0;
    double se = 0.0;
    double t_stat = 0.0;
    double cohen_d = 0.0;
};

// Simulate R independent replications of M paths using Andersen QE scheme (zero hot-loop heap allocs)
QEMCResult run_qe_mc(const HestonParams& p, double T, int R, int M, int n_steps, uint64_t seed);

// Exposed single-path QE integrated variance for selftest zero-allocation audit
double qe_single_path_var(const HestonParams& p, double T, int n_steps, Xoshiro256PP& rng);

} // namespace symposion
