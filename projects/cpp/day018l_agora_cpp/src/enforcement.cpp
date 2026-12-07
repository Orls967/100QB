#include "enforcement.hpp"
#include <algorithm>
#include <cmath>

namespace agora {

EnforcementEnv EvaluateEnforcementAndWeather(
    std::size_t tick,
    const ScenarioConfig& sc,
    Xoshiro256Pp& rng
) {
    EnforcementEnv env{};
    const double base_patrol = [&]() {
        switch (sc.permit_regime) {
            case 0: return 0.35;
            case 1: return 0.55;
            case 2: return (tick % 10 < 3) ? 0.90 : 0.45;
            case 3: return (rng.NextF64() < 0.16) ? 0.95 : 0.48;
            default: return 0.62;
        }
    }();
    env.patrol_intensity = base_patrol;
    if (sc.disruption == 3 && tick >= 210 && tick < 420) {
        env.patrol_intensity = std::min(1.0, env.patrol_intensity + 0.34);
    }
    if (sc.policy == 3) {
        env.patrol_intensity = std::min(1.0, env.patrol_intensity + 0.25);
    }

    double rain = 1.0;
    if ((sc.disruption == 2 || sc.disruption == 9) && tick >= 240 && tick < 280) {
        rain = 0.45;
    }
    env.rain_factor = rain;

    const double phase = (2.0 * 3.14159265358979323846 * static_cast<double>(tick)) / 210.0;
    const double base_foot = [&]() {
        switch (sc.foot_regime) {
            case 0: return 6.0;
            case 1: return 10.5;
            case 2: return 10.0 + 3.5 * std::sin(phase * 3.0);
            case 3: return (tick % 7 >= 5) ? 16.0 : 8.5;
            case 4: return (tick >= 150 && tick < 185) ? 21.0 : 9.0;
            case 5: return 9.5 * rng.SampleGammaApprox(2.2, 0.5);
            case 6: return (tick % 2 == 1) ? 14.0 : 7.5;
            case 7: return 8.0 + 0.008 * static_cast<double>(tick);
            default: return 10.2;
        }
    }();

    const double cluster_shock = (sc.foot_regime == 8 || sc.disruption == 1 || sc.disruption == 9)
        ? std::clamp(rng.SampleGammaApprox(3.0, 0.42), 0.7, 2.2)
        : 1.0;

    for (std::size_t c = 0; c < kNumClusters; ++c) {
        double m = base_foot * (0.86 + 0.032 * static_cast<double>(c));
        if ((sc.disruption == 1 || sc.disruption == 9) && c < 3 && tick >= 180 && tick < 230) {
            m *= 2.05;
        }
        if (sc.foot_regime == 8 && c < 3) {
            m *= cluster_shock;
        }
        if (sc.disruption == 7 && tick >= 210 && tick < 420) {
            m *= 0.74;
        }
        if (sc.disruption == 8 && c >= 5 && tick >= 300 && tick < 330) {
            m *= 0.62;
        }
        if (sc.policy == 6) {
            m *= 1.16; // POL_6_ExtendedNightHours attracts additional customers
        }
        env.cluster_foot_mult[c] = std::max(1.0, m);
    }
    return env;
}

} // namespace agora
