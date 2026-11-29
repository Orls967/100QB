#pragma once
#include "io.hpp"
#include <string>
#include <vector>

namespace fed {

struct StageInvariantResult {
    bool ok = true;
    int stages_verified = 0;
    std::vector<std::string> errors;
};

StageInvariantResult verify_all_stage_invariants(
    const RunContext& ctx,
    const SharedMetrics11a& m);

} // namespace fed
