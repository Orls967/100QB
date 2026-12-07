#include "siting.hpp"
#include <algorithm>
#include <cmath>

namespace komorebi {

SitingState SitingState::Create(int64_t initial_free_hours) {
    SitingState st;
    st.free_charger_hours = initial_free_hours;
    st.ledger.initial_free_charger_hour_unit = initial_free_hours;
    st.ledger.final_free_charger_hour_unit = initial_free_hours;
    return st;
}

void PlaceAndExpandChargers(
    SitingState& state,
    const ScenarioParams& params,
    size_t tick,
    int64_t opened_base,
    int64_t vehicles_charged,
    double noise_factor) {
    const double failure_wave = (params.disruption == Disruption::D4ChargerFailureWave && tick >= 210 && tick < 420) ? 0.70 : 1.00;
    // POL_4 memperluas pengisi cepat jalan raya; POL_5 membuka slot reservasi terdedikasi
    const double expand_mult = (params.policy == 4) ? 1.28
                             : (params.policy == 5) ? 1.18
                             : (params.policy == 3 || params.policy == 8) ? 1.08
                                                                          : 1.00;

    const int64_t opened = std::max<int64_t>(0, static_cast<int64_t>(std::llround(static_cast<double>(opened_base) * failure_wave * expand_mult)));
    state.free_charger_hours += opened;
    state.ledger.opened_charger_hour_unit += opened;

    const int64_t used = std::min(state.free_charger_hours, std::max<int64_t>(0, vehicles_charged));
    state.free_charger_hours -= used;
    state.ledger.used_charger_hour_unit += used;

    // Jam hilang menganggur:
    // - POL_5 (reservasi) menaikkan no-show idle
    // - POL_4 (perluasan jalan raya) menaikkan off-peak idle
    const bool is_offpeak = (tick % 24) < 8 || (tick % 24) >= 20;
    const double noshow_rate = (params.policy == 5) ? (0.085 * noise_factor) : (0.045 * noise_factor);
    const double offpeak_rate = (params.policy == 4 && is_offpeak) ? (0.18 * noise_factor)
                              : is_offpeak ? (0.07 * noise_factor)
                                           : (0.03 * noise_factor);

    const int64_t noshow_idle = std::min(state.free_charger_hours, static_cast<int64_t>(std::llround(static_cast<double>(state.free_charger_hours) * noshow_rate)));
    const int64_t rem_free = state.free_charger_hours - noshow_idle;
    const int64_t offpeak_idle = std::min(rem_free, static_cast<int64_t>(std::llround(static_cast<double>(rem_free) * offpeak_rate)));

    state.free_charger_hours -= (noshow_idle + offpeak_idle);
    state.ledger.idle_lost_charger_hour_unit += (noshow_idle + offpeak_idle);
    state.ledger.final_free_charger_hour_unit = state.free_charger_hours;

    state.no_show_idle_sum += static_cast<double>(noshow_idle);
    state.offpeak_idle_sum += static_cast<double>(offpeak_idle);
}

}  // namespace komorebi
