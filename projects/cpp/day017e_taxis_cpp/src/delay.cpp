#include "delay.hpp"

#include <algorithm>
#include <cmath>

namespace taxis {

DelayResult propagate_delay_across_dependencies(
    Xoshiro256PP& prng,
    int tick,
    uint8_t delay_regime,
    uint8_t disruption,
    const PolicyConfig& pol,
    const std::array<int64_t, kNumClusters>& serviceable_ts,
    const std::array<double, kNumClusters>& crew_avail,
    std::array<int64_t, kNumClusters>& cluster_delay
) {
    DelayResult res;

    for (int c = 0; c < kNumClusters; ++c) {
        // 1. Primary delay generation by DELAY_0..DELAY_4
        double p_prob = 0.05;
        double p_mag = 2.0;
        switch (delay_regime) {
            case 0: p_prob = 0.03; p_mag = 1.5; break; // DELAY_0_NearZero
            case 1: p_prob = 0.08; p_mag = 3.5; break; // DELAY_1_RareIndependent
            case 2: p_prob = (c <= 3) ? 0.22 : 0.06; p_mag = 4.0; break; // DELAY_2_CorridorClustered
            case 3: p_prob = 0.14; p_mag = 6.0; break; // DELAY_3_CascadingLongRecov
            case 4: p_prob = 0.30; p_mag = 2.2; break; // DELAY_4_FrequentSmallThinBuf
            default: break;
        }
        if ((disruption == 1 || disruption == 9) && tick >= 150 && tick < 180 && c <= 3) {
            p_prob = 0.55;
            p_mag += 5.0;
        }

        int64_t prim = 0;
        if (prng.uniform01() < p_prob) {
            prim = std::max<int64_t>(1, static_cast<int64_t>(std::llround(p_mag * prng.log_normal(0.0, 0.35))));
        }
        cluster_delay[c] += prim;
        res.primary_delay += prim;

        // 2. Contagion from neighbor cluster & resource bottlenecks (slot, trainset, crew, connection)
        const int prev_c = (c + kNumClusters - 1) % kNumClusters;
        int64_t prop = cluster_delay[prev_c] / 5;
        if (serviceable_ts[c] < 10) {
            prop += 2;
        }
        if (crew_avail[c] < 0.80) {
            prop += 2;
        }
        if (pol.hold_for_connections && cluster_delay[prev_c] > 2) {
            // POL_3 holds connecting services -> propagates extra delay downstream
            prop += 2 + cluster_delay[prev_c] / 6;
        }
        cluster_delay[c] += prop;
        res.propagated_delay += prop;

        // 3. Schedule buffer absorption (POL_2 increases buffer absorption)
        int64_t buf_cap = (delay_regime == 4) ? 1 : 2;
        if (pol.schedule_time_buffer) {
            buf_cap += 3;
        }
        const int64_t absorbed = std::min(cluster_delay[c], buf_cap);
        cluster_delay[c] -= absorbed;
        res.absorbed_delay += absorbed;

        // 4. Recovery with synthetic lag
        int64_t recov_rate = (delay_regime == 3) ? 2 : 3;
        if (pol.hub_spare_trainsets || pol.relief_crew_pool) {
            recov_rate += 1;
        }
        const int64_t recov = std::min(cluster_delay[c], std::max<int64_t>(1, cluster_delay[c] / 3 + recov_rate - 2));
        cluster_delay[c] -= recov;
        res.recovered_delay += recov;

        res.total_services += 1;
        if (cluster_delay[c] <= 3) {
            res.on_time_services += 1;
        }
    }

    return res;
}

} // namespace taxis
