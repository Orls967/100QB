#pragma once
#include "io.hpp"
#include "selftest.hpp"

namespace fed {

void run_stages_ad(RunContext& ctx, SharedMetrics11a& m, const SelftestOutcome& st);
void run_stages_eg(RunContext& ctx, SharedMetrics11a& m);

} // namespace fed
