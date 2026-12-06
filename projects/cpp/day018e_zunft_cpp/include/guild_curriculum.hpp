#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "materials.hpp"
#include "registry.hpp"

namespace zunft {

constexpr std::size_t TRACKS_PER_ECO = 16;

struct ApprenticeshipTrack {
    std::size_t eco_id;
    std::size_t track_idx;
    const char* track_code;
    double master_hours_req;
    double apprentice_lag_ticks;
    double transfer_alpha;
    double transfer_beta;
    double retirement_vulnerability;
    double rotation_adaptability;
};

const std::array<ApprenticeshipTrack, NUM_ECOSYSTEMS * TRACKS_PER_ECO>& apprenticeship_track_catalog();
bool verify_curriculum_tracks(const Registry& reg);
std::vector<double> compute_guild_resilience(SkillRegime skill_reg);

} // namespace zunft
