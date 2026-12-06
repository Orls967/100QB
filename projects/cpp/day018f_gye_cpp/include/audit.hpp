#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace gye {

bool verify_reference_trace(
    const std::vector<std::string>& sc_col,
    const std::vector<std::size_t>& tick_col,
    const std::vector<std::string>& event_col);

} // namespace gye
