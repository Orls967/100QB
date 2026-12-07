#include "brine.hpp"

#include <algorithm>
#include <cmath>

namespace clepsydra {

BrineStepOut ScheduleBrineStep(
    std::size_t tick,
    const ScenarioParams& sc,
    FederationState& state) {

    const CapacitySpec cap = capacity_spec(sc.cap_level);
    double outfall_mult = 1.0;
    if (sc.disruption == 6 && tick >= 420 && tick < 630) {
        outfall_mult = 0.55; // D6_BrineOutfallLimit
    }
    const std::int64_t max_outfall = static_cast<std::int64_t>(std::round(static_cast<double>(cap.outfall_cap) * outfall_mult));
    const std::int64_t evap_cap = (sc.policy == 4) ? (cap.outfall_cap * 3 / 2) : (cap.outfall_cap / 3);

    std::int64_t stock = state.brine_stock[11];
    const std::int64_t discharged = std::min(stock, max_outfall);
    stock -= discharged;

    std::int64_t processed = 0;
    if (stock > 0) {
        processed = std::min(stock, evap_cap);
        stock -= processed;
    }
    state.brine_stock[11] = stock;

    BrineStepOut out{};
    out.discharged_brine = discharged;
    out.processed_brine = processed;
    out.process_energy_req = static_cast<std::int64_t>(std::round(static_cast<double>(processed) * 0.85));
    out.outfall_violations = (stock > max_outfall) ? 1 : 0;
    return out;
}

} // namespace clepsydra
