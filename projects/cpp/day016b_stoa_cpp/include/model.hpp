#pragma once

#include "catalog.hpp"
#include "pairs.hpp"
#include "queue.hpp"
#include "registry.hpp"
#include "rng.hpp"
#include "types.hpp"
#include "wear.hpp"

namespace stoa {

struct PolicyLevers {
    int32_t sync_period = 30;
    double loan_days_factor = 1.0;
    double wear_mult = 1.0;
    double preventive_boost = 0.0;
    double courier_cap_mult = 1.0;
    double interlib_delay_mult = 1.0;
    double popular_stock_boost = 0.0;
    double demand_cap_mult = 1.0;
    double rejection_cut = 0.0;
    double handling_cost_mult = 1.0;
};

struct ScenarioScratch {
    PairScratch pair_scratch{};
    CatalogSync catalog{};
    HoldQueue queue{};
    WearEngine wear{};
    ZipfSampler zipf{};
};

PolicyLevers resolve_policy_levers(PolicyId pol);

ScenarioMetrics simulate_scenario(
    const Registry& reg,
    const PairNetwork& net,
    ScenarioScratch& scratch,
    const ScenarioParams& params,
    bool placebo_zero_label = false);

} // namespace stoa
