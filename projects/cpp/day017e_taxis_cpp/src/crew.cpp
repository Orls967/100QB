#include "crew.hpp"

#include <algorithm>

namespace taxis {

CrewResult rotate_crews(
    Xoshiro256PP& prng,
    int tick,
    uint8_t disruption,
    const PolicyConfig& pol,
    const std::array<int64_t, kNumClusters>& active_services,
    std::array<double, kNumClusters>& crew_avail,
    int64_t& relief_pool
) {
    CrewResult res;
    double sum_avail = 0.0;

    for (int c = 0; c < kNumClusters; ++c) {
        double avail = 0.94 - 0.02 * prng.uniform01();
        if ((disruption == 5 || disruption == 9) && tick >= 210 && tick < 420) {
            // D5_CrewShortage / D9 across cycle 2
            avail -= 0.24;
        }
        if (active_services[c] > 6) {
            avail -= 0.04;
        }

        // POL_5_ReliefCrewPool: deploys relief crew when availability drops below 0.85
        if (pol.relief_crew_pool && avail < 0.85 && relief_pool > 0) {
            --relief_pool;
            avail = std::min(0.98, avail + 0.20);
            res.overtime_unit += 4;
        } else if (avail < 0.78) {
            res.overtime_unit += 1;
        }

        avail = std::clamp(avail, 0.35, 1.0);
        crew_avail[c] = avail;
        sum_avail += avail;
    }

    res.mean_crew_avail = sum_avail / static_cast<double>(kNumClusters);
    return res;
}

} // namespace taxis
