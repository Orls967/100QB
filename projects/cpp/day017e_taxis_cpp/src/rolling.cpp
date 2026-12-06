#include "rolling.hpp"

#include <algorithm>

namespace taxis {

RollingResult rotate_trainsets(
    Xoshiro256PP& prng,
    int tick,
    uint8_t disruption,
    const PolicyConfig& pol,
    const std::array<int64_t, kNumClusters>& active_services,
    std::array<int64_t, kNumClusters>& serviceable_ts,
    std::array<int64_t, kNumClusters>& maint_queue,
    int64_t& hub_spare_pool
) {
    RollingResult res;

    for (int c = 0; c < kNumClusters; ++c) {
        // 1. Trainset failures (higher under D3_TrainsetBreakdown in ticks 200..260)
        double fail_prob = 0.015;
        if (disruption == 3 && tick >= 200 && tick < 260 && (c % 2 == 0)) {
            fail_prob = 0.14;
        }
        int64_t failed = 0;
        if (serviceable_ts[c] > 2 && prng.uniform01() < fail_prob) {
            failed = 1;
            if (disruption == 3 && serviceable_ts[c] > 4) {
                failed = 2;
            }
        }
        if (failed > serviceable_ts[c]) failed = serviceable_ts[c];
        serviceable_ts[c] -= failed;
        maint_queue[c] += failed;
        res.failed_ts += failed;

        // 2. Scheduled maintenance withdrawal every 30 ticks per cluster
        int64_t withdrawn = 0;
        if ((tick + c * 3) % 30 == 0 && serviceable_ts[c] > 3) {
            withdrawn = 1;
            serviceable_ts[c] -= withdrawn;
            maint_queue[c] += withdrawn;
            res.withdrawn_maint += withdrawn;
        }

        // 3. POL_1_HubSpareTrainsets: deploy spare from hub pool to cover failure immediately
        if (pol.hub_spare_trainsets && failed > 0 && hub_spare_pool > 0) {
            const int64_t deploy = std::min(failed, hub_spare_pool);
            hub_spare_pool -= deploy;
            serviceable_ts[c] += deploy;
            res.restored_ts += deploy;
        }
        if (pol.hub_spare_trainsets) {
            res.standby_cost_unit += 2;
        }

        // 4. Maintenance bay restoration (slowed during D8_DepotMaintenanceBacklog in cycle 2: 210..419)
        int64_t restore_cap = 1;
        if (disruption == 8 && tick >= 210 && tick < 420 && (tick % 3 != 0)) {
            restore_cap = 0;
        }
        if (maint_queue[c] > 0 && restore_cap > 0) {
            const int64_t rest = std::min(maint_queue[c], restore_cap);
            maint_queue[c] -= rest;
            serviceable_ts[c] += rest;
            res.restored_ts += rest;
        }

        const int64_t denom = std::max<int64_t>(1, serviceable_ts[c] + maint_queue[c]);
        const double util = std::min(1.0, static_cast<double>(active_services[c]) / static_cast<double>(denom));
        res.util_ratio_sum += util;
    }

    return res;
}

} // namespace taxis
