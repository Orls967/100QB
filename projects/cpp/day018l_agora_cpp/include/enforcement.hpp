#pragma once
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include <array>

namespace agora {

struct EnforcementEnv {
    double patrol_intensity;
    double rain_factor;
    std::array<double, kNumClusters> cluster_foot_mult;
};

EnforcementEnv EvaluateEnforcementAndWeather(
    std::size_t tick,
    const ScenarioConfig& sc,
    Xoshiro256Pp& rng
);

} // namespace agora
