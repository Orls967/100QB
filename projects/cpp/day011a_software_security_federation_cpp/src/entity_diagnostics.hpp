#pragma once
#include "config.hpp"
#include "registry.hpp"
#include <array>
#include <string>

namespace fed {

struct EntityRiskSummary {
    std::array<int, NUM_ECOSYSTEMS> high_exposure_count{};
    std::array<int, NUM_ECOSYSTEMS> high_capacity_count{};
    std::array<double, NUM_ECOSYSTEMS> mean_trust{};
    std::array<double, NUM_ECOSYSTEMS> mean_patch_skill{};
    int total_entities_checked = 0;
    int unused_roles = 0;
};

EntityRiskSummary compute_entity_risk_summary(const Registry& reg);
std::string format_entity_risk_summary_csv(const EntityRiskSummary& s);

} // namespace fed
