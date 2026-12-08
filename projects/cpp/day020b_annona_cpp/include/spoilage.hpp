#pragma once

#include "ecosystems.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include "stock.hpp"
#include <vector>

namespace annona::spoilage {

void apply_moisture_and_spoilage(
    rng::Xoshiro256pp& g,
    int t,
    const std::array<ecosystems::EcoProfile, registry::kNumEcosystems>& profs,
    std::vector<stock::EcoStockState>& states,
    const scenarios::ScenarioSpec& sc
) noexcept;

double compute_moisture_risk_index(int t, int cluster_id, scenarios::Disruption dis) noexcept;
double estimate_expected_shelf_life(const ecosystems::EcoProfile& prof, double moisture_idx) noexcept;

} // namespace annona::spoilage
