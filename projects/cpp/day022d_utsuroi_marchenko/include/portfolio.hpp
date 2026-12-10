#pragma once

#include "estimators.hpp"
#include "population.hpp"

namespace utsuroi {

double compute_gmv_risk_ratio(
    const PopulationModel& pop,
    ReplicationWorkspace& ws,
    const std::vector<double>& d_est);

EstimatorEvalResult evaluate_replication(
    const PopulationModel& pop,
    ReplicationWorkspace& ws);

}  // namespace utsuroi
