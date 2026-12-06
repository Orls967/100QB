#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "registry.hpp"
#include "report_svg.hpp"
#include "scenarios.hpp"
#include "stats.hpp"

namespace transhumance {

constexpr std::size_t STAGE_SUBENTRIES_PER_STAGE = 310;

struct StageManifestSummary {
    std::size_t stage_count = NUM_STAGES;
    std::size_t subentry_count = NUM_STAGES * STAGE_SUBENTRIES_PER_STAGE;
    std::size_t total_manifest_entries = 0;
};

StageManifestSummary write_stages_and_manifest(
    const std::string& stages_dir,
    const std::string& summary_json_path,
    const Registry& reg,
    const std::vector<ScenarioResult>& results,
    const AllStatsReport& stats,
    const SvgReportSummary& svg_sum);

} // namespace transhumance
