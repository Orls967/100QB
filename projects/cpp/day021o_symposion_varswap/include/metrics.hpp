#pragma once
#include <string>
#include <vector>

namespace symposion {

struct VacuousFlag {
    std::string criterion;
    std::string trigger;
};

double ols_slope(const std::vector<double>& x, const std::vector<double>& y);

std::string evaluate_criterion(
    bool pass_cond,
    bool partial_cond,
    bool is_stochastic,
    double se,
    double se_floor,
    double t_stat,
    double cohen_d,
    const std::string& criterion_id,
    std::vector<VacuousFlag>& vacuous_flags
);

} // namespace symposion
