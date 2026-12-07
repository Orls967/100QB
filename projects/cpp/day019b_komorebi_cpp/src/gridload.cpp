#include "gridload.hpp"
#include <algorithm>
#include <cmath>

namespace komorebi {

GridLoadState GridLoadState::Create(int64_t initial_energy, double cap_mult) {
    GridLoadState st;
    st.available_energy = initial_energy;
    st.storage_charge = 40.0 * cap_mult;
    st.ledger.initial_available_energy_unit = initial_energy;
    st.ledger.final_available_energy_unit = initial_energy;
    return st;
}

void ScheduleChargingLoad(
    GridLoadState& state,
    const ScenarioParams& params,
    size_t tick,
    int64_t charged_vehicles,
    int64_t supplied_raw,
    double solar_factor,
    double noise_factor) {
    const double supply_mult = params.GridSupplyFactor(tick);
    const int64_t supplied = std::max<int64_t>(0, static_cast<int64_t>(std::llround(static_cast<double>(supplied_raw) * supply_mult * solar_factor)));

    state.available_energy += supplied;
    state.ledger.supplied_energy_unit += supplied;

    // Permintaan energi dari kendaraan yang mengisi + penyanggaan penyimpanan (POL_3 & POL_8)
    const double peak_shave = (params.policy == 2) ? 0.84
                            : (params.policy == 3) ? 0.89
                            : (params.policy == 8) ? 0.81
                            : (params.policy == 1) ? 0.91
                            : 1.00;
    const double heat_surge = (params.disruption == Disruption::D2HeatWave && tick >= 180 && tick < 220) ? 1.35
                            : (params.disruption == Disruption::D9CompoundHolidayHeat && tick >= 180 && tick < 220) ? 1.30
                            : 1.00;

    const double raw_demand = static_cast<double>(std::max<int64_t>(1, charged_vehicles)) * 3.2 * heat_surge * noise_factor;
    const double effective_load = raw_demand * peak_shave;

    const int64_t feeder_cap = std::max<int64_t>(10, static_cast<int64_t>(std::llround(48.0 * params.CapacityMultiplier() * supply_mult)));
    const int64_t wanted_energy = std::min(state.available_energy, static_cast<int64_t>(std::llround(effective_load)));

    const int64_t delivered = std::min(wanted_energy, feeder_cap);
    const int64_t excess = std::max<int64_t>(0, wanted_energy - feeder_cap);
    const int64_t storage_absorb = (params.policy == 3 || params.policy == 8) ? std::min<int64_t>(excess, 8) : 0;
    const int64_t curtailed = std::max<int64_t>(0, excess - storage_absorb);

    state.available_energy -= (delivered + curtailed);
    state.ledger.delivered_energy_unit += delivered;
    state.ledger.curtailed_energy_unit += curtailed;
    state.ledger.final_available_energy_unit = state.available_energy;

    const double tick_peak = effective_load * (0.95 + 0.08 * static_cast<double>(tick % 5));
    state.peak_load_max = std::max(state.peak_load_max, tick_peak);
    state.peak_load_sum += tick_peak;
}

}  // namespace komorebi
