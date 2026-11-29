#pragma once
#include "io.hpp"
#include "selftest.hpp"
#include <array>
#include <cstdint>

namespace nawasagara {

void run_groups_ad(RunContext& ctx, SharedMetrics10i& m, const SelftestOutcome& st);
void run_groups_eg(RunContext& ctx, SharedMetrics10i& m, const std::array<uint64_t, 3>& worker_hashes, bool repeat_identical);

} // namespace nawasagara
