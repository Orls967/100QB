#pragma once

#include "population.hpp"

namespace utsuroi {

struct EstimatorEvalResult {
    double frob_m0;
    double frob_m1;
    double frob_m2;
    double frob_m3;
    double rr_m0;
    double rr_m1;
    double rr_m2;
    double rr_m3;
    double lam1;
    double overlap1_sq;
    int detected_spikes;
};

void compute_denoised_eigenvalues(
    const PopulationModel& pop,
    ReplicationWorkspace& ws);

double compute_spectral_frob_rel_loss(
    const PopulationModel& pop,
    const std::vector<double>& d_est,
    const std::vector<double>& d_oracle);

}  // namespace utsuroi
