#include "customers.hpp"
#include <algorithm>
#include <cmath>

namespace agora {

CustomerTickOutcome TurnOverCustomers(
    std::size_t tick,
    const ScenarioConfig& sc,
    const EnforcementEnv& env,
    const SlotTickOutcome& slot_out,
    std::array<int64_t, kNumClusters>& browsing_customers,
    Xoshiro256Pp& rng
) {
    (void)tick;
    int64_t arr_tot = 0;
    int64_t pur_tot = 0;
    int64_t dep_tot = 0;
    double max_rev = 0.0;
    double min_rev = 1e9;
    double rev_sum = 0.0;

    double rain_mitigation = env.rain_factor;
    if (sc.policy == 5 || sc.policy == 8) {
        // POL_5_RainCanopies shields stalls during rainstorms
        rain_mitigation = std::min(1.0, env.rain_factor + 0.42);
    }

    for (std::size_t c = 0; c < kNumClusters; ++c) {
        const int64_t arr = std::max<int64_t>(1, rng.SamplePoisson(env.cluster_foot_mult[c]));
        browsing_customers[c] += arr;
        arr_tot += arr;

        double buy_p = rng.SampleBetaApprox(3.8, 4.2) * rain_mitigation * slot_out.location_match_quality;
        buy_p *= (0.75 + 0.35 * slot_out.slot_utilization);
        buy_p = std::clamp(buy_p, 0.08, 0.90);

        const int64_t servable = std::min(browsing_customers[c], std::max<int64_t>(2, slot_out.allocated_slots / 3));
        const int64_t pur = std::min(servable, static_cast<int64_t>(std::round(static_cast<double>(servable) * buy_p)));
        browsing_customers[c] -= pur;
        pur_tot += pur;

        int64_t dep = 0;
        if (browsing_customers[c] > 6) {
            dep = (browsing_customers[c] - 6) / 2;
            browsing_customers[c] -= dep;
        }
        dep_tot += dep;

        const double clu_rev = static_cast<double>(pur) * (12.0 + 3.0 * slot_out.location_match_quality);
        rev_sum += clu_rev;
        max_rev = std::max(max_rev, clu_rev);
        min_rev = std::min(min_rev, clu_rev);
    }

    const double eq_gap = (max_rev - min_rev) / (max_rev + 1.0);
    return CustomerTickOutcome{
        arr_tot,
        pur_tot,
        dep_tot,
        rev_sum / static_cast<double>(kNumClusters),
        eq_gap,
    };
}

} // namespace agora
