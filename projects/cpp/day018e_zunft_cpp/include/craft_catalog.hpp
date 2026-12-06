#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "registry.hpp"

namespace zunft {

struct CraftGuildSpec {
    std::size_t eco_id;
    std::size_t family_id;
    const char* craft_code;
    double material_intensity;
    double skill_hours_per_unit;
    double spoilage_susceptibility;
    double salvage_compatibility;
    double authenticity_weight;
    std::size_t min_apprentice_ticks;
};

const std::array<CraftGuildSpec, NUM_ECOSYSTEMS * NUM_FAMILIES>& craft_guild_catalog();
bool verify_craft_catalog(const Registry& reg);
std::vector<double> compute_eco_craft_complexity(const Registry& reg);

} // namespace zunft
