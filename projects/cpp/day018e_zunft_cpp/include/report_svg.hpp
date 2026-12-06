#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "scenarios.hpp"
#include "stats.hpp"

namespace zunft {

constexpr std::size_t TARGET_SVG_COUNT = 49200;
constexpr std::size_t MAX_SVG_BYTES = 15360;

struct SvgReportSummary {
    std::size_t total_svgs = 0;
    std::size_t unique_hashes = 0;
    std::size_t min_bytes = 0;
    std::size_t med_bytes = 0;
    std::size_t max_bytes = 0;
    std::size_t chart_types = 6;
    std::string combined_fnv1a_hex;
};

SvgReportSummary generate_svg_suite(
    const std::string& svgs_dir,
    const std::vector<ScenarioResult>& results,
    const AllStatsReport& stats,
    std::size_t workers,
    std::size_t count = TARGET_SVG_COUNT);

} // namespace zunft
