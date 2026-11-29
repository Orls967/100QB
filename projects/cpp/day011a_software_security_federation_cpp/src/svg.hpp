#pragma once
#include <string>
#include <vector>

namespace fed {

struct SvgBarItem {
    std::string label;
    double value;
    std::string color;
};

std::string render_bar_svg(
    const std::string& title,
    const std::string& subtitle,
    const std::string& y_label,
    const std::vector<SvgBarItem>& items);

std::string render_line_svg(
    const std::string& title,
    const std::string& subtitle,
    const std::string& x_label,
    const std::string& y_label,
    const std::vector<std::vector<double>>& series,
    const std::vector<std::string>& names,
    const std::vector<std::string>& colors);

std::string render_matrix_svg(
    const std::string& title,
    const std::string& subtitle,
    const std::vector<std::string>& row_labels,
    const std::vector<std::string>& col_labels,
    const std::vector<std::vector<double>>& values);

bool validate_svg_xml(const std::string& xml);

} // namespace fed
