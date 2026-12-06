#pragma once

#include <cstddef>
#include <string>
#include <vector>
#include "scenarios.hpp"
#include "stats.hpp"

namespace gye {

constexpr std::size_t TARGET_SVG_COUNT = 246000;

struct SvgReportSummary {
    std::size_t total_svgs = 0;
    std::size_t unique_hashes = 0;
    std::size_t svg_chart_types = 6;
    std::size_t min_bytes = 0;
    std::size_t med_bytes = 0;
    std::size_t max_bytes = 0;
    std::string combined_fnv1a_hex;
    std::vector<std::string> sample_paths;
};

SvgReportSummary generate_svg_suite(
    const std::string& svg_dir,
    const std::vector<ScenarioResult>& results,
    const AllStatsReport& stats,
    std::size_t workers,
    std::size_t target_count = TARGET_SVG_COUNT);

} // namespace gye
