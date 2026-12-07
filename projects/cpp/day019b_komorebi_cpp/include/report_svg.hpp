#pragma once

#include "model.hpp"
#include <string>
#include <vector>

namespace komorebi {

inline constexpr size_t kTargetSvgCount = 6600;
inline constexpr size_t kSvgChartTypes = 6;

struct SvgStats {
    size_t svg_count = 0;
    size_t chart_types = 0;
    size_t min_bytes = 0;
    size_t median_bytes = 0;
    size_t max_bytes = 0;
    size_t unique_hashes = 0;
    std::string det_svg_fnv1a;
};

bool GenerateSvgs(const std::string& out_dir, const std::vector<ScenarioResult>& results, size_t count, SvgStats& stats_out);

}  // namespace komorebi
