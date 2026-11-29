#pragma once
#include "config.hpp"
#include "dep_graph.hpp"
#include "model.hpp"
#include "registry.hpp"
#include "scenario.hpp"
#include <string>
#include <vector>

namespace fed {

struct TimelineMilestone {
    std::string sentinel_id;
    std::string vuln_code;
    std::string policy_code;
    double detect_step;
    double disclosure_step;
    double patch_step;
    double yank_step;
    double prod_rollout_step;
    double exposure_duration;
    double downtime;
};

std::vector<TimelineMilestone> build_sentinel_timelines(
    const std::vector<SentinelDef>& sentinels,
    const Registry& reg,
    const DepGraph& graph);

std::string format_sentinel_timelines_csv(
    const std::vector<TimelineMilestone>& rows);

} // namespace fed
