#pragma once
#include "model.hpp"
#include <vector>

namespace fed {

struct SentinelDef {
    int idx;
    std::string id;
    std::string label;
    ScenarioParams base_params;
};

struct CrnRecord {
    int sentinel_idx = 0;
    int policy_id = 0;
    int rep = 0;
    int64_t prod_exposure_fp = 0;
    int64_t downtime_fp = 0;
    int64_t cost_fp = 0;
    int64_t fp_rate_fp = 0;
};

std::vector<ScenarioParams> build_factorial_jobs(bool small);
std::vector<ScenarioResult> run_factorial(const std::vector<ScenarioParams>& jobs, int workers);
std::vector<SentinelDef> build_sentinels_32();
std::vector<CrnRecord> run_crn_ensemble(
    const std::vector<SentinelDef>& sentinels,
    int reps,
    int workers);

} // namespace fed
