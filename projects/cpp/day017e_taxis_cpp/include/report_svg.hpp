#pragma once

#include "model.hpp"

#include <string>
#include <vector>

namespace taxis {

constexpr int kTargetSVGCount = 6555;

struct SVGStats {
    int count = 0;
    int chart_types = 6;
    int min_bytes = 0;
    int med_bytes = 0;
    int max_bytes = 0;
    int unique_hashes = 0;
    std::string det_svg_fnv1a;
};

SVGStats generate_svgs(const std::string& out_dir, const std::vector<ScenarioResult>& results, int count);

} // namespace taxis
