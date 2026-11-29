#pragma once
#include "config.hpp"
#include "model.hpp"
#include <array>
#include <string>
#include <vector>

namespace fed {

struct RecoveryWave {
    int wave_id;
    int ecosystem_id;
    std::string ecosystem_code;
    double mean_step;
    double readiness_score;
    bool converged;
};

std::vector<RecoveryWave> plan_cross_ecosystem_recovery(
    const std::vector<ScenarioResult>& results);

std::string format_recovery_plan_csv(
    const std::vector<RecoveryWave>& waves);

} // namespace fed
