#pragma once
#include <string>
#include <vector>

namespace fed {

struct ForestPoint {
    std::string label;
    double mean;
    double lo;
    double hi;
};

std::string render_forest_svg(
    const std::string& title,
    const std::string& subtitle,
    const std::string& x_label,
    const std::vector<ForestPoint>& points);

} // namespace fed
