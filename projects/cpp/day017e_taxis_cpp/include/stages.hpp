#pragma once

#include "model.hpp"
#include "registry.hpp"

#include <string>
#include <vector>

namespace taxis {

constexpr int kNumStages = 165;
constexpr int kTargetManifestEntries = 105660; // >= 105,470

int run_stages(const std::string& out_dir, const Registry& reg, const std::vector<ScenarioResult>& results);

} // namespace taxis
