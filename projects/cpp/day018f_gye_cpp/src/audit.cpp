#include "audit.hpp"

#include "registry.hpp"

namespace gye {

bool verify_reference_trace(
    const std::vector<std::string>& sc_col,
    const std::vector<std::size_t>& tick_col,
    const std::vector<std::string>& event_col) {
    if (sc_col.empty() || sc_col.size() != tick_col.size() || sc_col.size() != event_col.size()) {
        return false;
    }
    for (std::size_t i = 0; i < sc_col.size(); ++i) {
        if (sc_col[i].empty() || event_col[i].empty()) return false;
        if (tick_col[i] >= NUM_TICKS) return false;
    }
    return true;
}

} // namespace gye
