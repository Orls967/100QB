#pragma once

#include "model.hpp"
#include <string>
#include <vector>

namespace annona::report_svg {

inline constexpr int kTargetSVGCount = 6555;

struct SVGSummary {
    int count{0};
    int chart_types{6};
    int min_bytes{0};
    int med_bytes{0};
    int max_bytes{0};
    int unique_hashes{0};
    std::string det_svg_fnv1a;
};

SVGSummary generate_all(const std::string& svg_dir, const std::vector<model::ScenarioResult>& results);

} // namespace annona::report_svg
