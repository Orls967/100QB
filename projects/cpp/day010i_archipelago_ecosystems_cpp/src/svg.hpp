#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace nawasagara {

std::string escape_xml(const std::string& s);
bool validate_svg_xml(const std::string& s);
std::string render_bar_svg(const std::string& title, const std::string& subtitle, const std::vector<std::string>& labels, const std::vector<int64_t>& vals_fp, const std::string& unit);
std::string render_series_svg(const std::string& title, const std::string& subtitle, const std::vector<std::vector<int64_t>>& series, const std::vector<std::string>& names);
std::string render_heatmap_svg(const std::string& title, const std::string& subtitle, const std::vector<std::string>& row_labels, const std::vector<std::string>& col_labels, const std::vector<std::vector<int64_t>>& grid, int64_t min_v, int64_t max_v);

} // namespace nawasagara
