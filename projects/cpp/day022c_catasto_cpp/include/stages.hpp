#pragma once

#include <string>

namespace catasto {

constexpr int kTotalStages = 165;

int execute_all_stages(const std::string& stages_dir, int scenario_count, int svg_count, int trace_count);

}  // namespace catasto
