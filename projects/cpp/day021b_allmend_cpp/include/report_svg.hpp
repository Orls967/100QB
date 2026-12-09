#pragma once
#include "model.hpp"
#include <string>
#include <vector>

namespace allmend {

constexpr int TARGET_SVG_COUNT = 6555;
constexpr int NUM_CHART_TYPES = 6;

struct SVGSummary {
    int count;
    int chart_types;
    int min_bytes;
    int med_bytes;
    int max_bytes;
    int unique_hashes;
    std::string det_svg_fnv1a;
};

SVGSummary generate_all_svgs(const std::string& dir, const std::vector<ScenarioResult>& results);

} // namespace allmend
