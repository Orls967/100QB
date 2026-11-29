#pragma once
#include "config.hpp"
#include "scenario.hpp"
#include <string>
#include <vector>

namespace fed {

struct CrnContrastSummary {
    int policy_id = 0;
    std::string policy_code;
    double mean_diff_exposure = 0.0;
    double ci95_lo = 0.0;
    double ci95_hi = 0.0;
    double mean_diff_downtime = 0.0;
    double mean_diff_cost = 0.0;
    int sentinels_improved = 0;
    int sentinels_worsened = 0;
};

std::vector<CrnContrastSummary> compute_global_crn_contrasts(
    const std::vector<SentinelDef>& sentinels,
    const std::vector<CrnRecord>& records,
    int reps);

std::string format_global_crn_contrasts_csv(
    const std::vector<CrnContrastSummary>& rows);

} // namespace fed
