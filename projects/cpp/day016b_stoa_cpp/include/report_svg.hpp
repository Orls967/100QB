#pragma once

#include "registry.hpp"
#include "stats.hpp"
#include "types.hpp"
#include <cstdint>
#include <string>
#include <vector>

namespace stoa {

struct SvgReportStats {
    int32_t svg_files = 0;
    int32_t chart_types = 6;
    int32_t unique_hashes = 0;
    int32_t min_bytes = 0;
    int32_t med_bytes = 0;
    int32_t max_bytes = 0;
    int32_t invalid_xml = 0;
    int32_t oversize_count = 0;
    uint64_t det_svg_fnv1a = 0;
};

SvgReportStats generate_svg_suite(
    const Registry& reg,
    const std::vector<ScenarioMetrics>& rows,
    const StatsReport& stats,
    const std::string& svg_dir,
    int32_t target_count = MIN_SVG_FILES);

} // namespace stoa
