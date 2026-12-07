#pragma once
#include "enforcement.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include "slots.hpp"
#include <array>
#include <cstdint>

namespace agora {

struct CustomerTickOutcome {
    int64_t arriving_customers;
    int64_t purchasing_customers;
    int64_t departed_customers;
    double avg_cluster_revenue;
    double revenue_equity_gap;
};

CustomerTickOutcome TurnOverCustomers(
    std::size_t tick,
    const ScenarioConfig& sc,
    const EnforcementEnv& env,
    const SlotTickOutcome& slot_out,
    std::array<int64_t, kNumClusters>& browsing_customers,
    Xoshiro256Pp& rng
);

} // namespace agora
