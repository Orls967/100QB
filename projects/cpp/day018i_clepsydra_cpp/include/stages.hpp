#pragma once

#include <cstddef>
#include <string>

namespace clepsydra {

const char* stage_group(std::size_t idx);
std::size_t write_stages(const std::string& out_dir, std::size_t scenario_count, std::size_t svg_count);

} // namespace clepsydra
