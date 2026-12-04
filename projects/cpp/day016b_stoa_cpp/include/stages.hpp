#pragma once

#include "registry.hpp"
#include "types.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace stoa {

struct StageRecord {
    std::string stage_id;
    std::string group_code;
    std::string description;
    uint64_t artifact_hash = 0;
    bool completed = false;
};

struct StagesSummary {
    std::vector<StageRecord> stages;
    int32_t completed_count = 0;
    int64_t logical_manifest_entries = 0;
};

StagesSummary run_all_165_stages(
    const Registry& reg,
    const std::string& stages_dir,
    int32_t scenario_count,
    int32_t svg_count);

} // namespace stoa
