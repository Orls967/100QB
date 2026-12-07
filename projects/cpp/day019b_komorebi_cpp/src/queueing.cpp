#include "queueing.hpp"
#include <algorithm>
#include <cmath>

namespace komorebi {

QueueState QueueState::Create(int64_t initial_waiting) {
    QueueState st;
    st.waiting_highway = initial_waiting / 3;
    st.waiting_fleet = initial_waiting / 3;
    st.waiting_flexible = initial_waiting - st.waiting_highway - st.waiting_fleet;
    st.ledger.initial_waiting_vehicle_unit = initial_waiting;
    st.ledger.final_waiting_vehicle_unit = initial_waiting;
    return st;
}

void AssignVehiclesToChargers(QueueState& state, const ScenarioParams& params, const QueueStepInput& input) {
    const int64_t arr_hw = std::max<int64_t>(0, input.arrivals_highway);
    const int64_t arr_fl = std::max<int64_t>(0, input.arrivals_fleet);
    const int64_t arr_fx = std::max<int64_t>(0, input.arrivals_flexible);

    // POL_7 (subsidi pengisi rumah) mengurangi permintaan publik secara tidak merata
    const int64_t arr_fx_eff = (params.policy == 7) ? std::max<int64_t>(0, arr_fx - 1) : arr_fx;
    const int64_t total_arr = arr_hw + arr_fl + arr_fx_eff;

    state.waiting_highway += arr_hw;
    state.waiting_fleet += arr_fl;
    state.waiting_flexible += arr_fx_eff;
    state.ledger.arriving_vehicle_unit += total_arr;

    // Pengalihan internal antar-titik tidak dihitung ganda sebagai kedatangan/pengisian sistem
    const int64_t total_wait = state.waiting_highway + state.waiting_fleet + state.waiting_flexible;
    state.ledger.internal_transfer_vehicle_unit += std::min<int64_t>(2, total_wait / 30);

    // Kapasitas pengisian efektif per tick
    const double res_bonus = (params.policy == 5) ? 1.18 : 1.00;
    const double hw_bonus = (params.policy == 4) ? 1.24 : 1.00;
    const double smart_defer = (params.policy == 2 || params.policy == 8) ? 0.86 : 1.00;

    const double occ_norm = std::clamp(static_cast<double>(total_wait) / 120.0, 0.0, 1.0);
    const double rule_bias = RulePriorityScore(params.rule, occ_norm, occ_norm, 0.7, 0.5, 0.4, input.price_signal);

    const int64_t base_slots = std::max<int64_t>(1, input.free_charger_slots);
    const int64_t cap_total = std::clamp(
        static_cast<int64_t>(std::llround(static_cast<double>(base_slots) * 0.65 * res_bonus * (0.90 + 0.05 * rule_bias) * input.noise_factor)),
        int64_t{0},
        total_wait);

    // Alokasi ke highway, fleet, dan flexible menurut kebijakan
    const double hw_share = (params.policy == 4) ? 0.48 : 0.34;
    const double fl_share = (params.policy == 6) ? 0.46 : 0.30;

    int64_t ch_hw = std::min(state.waiting_highway, static_cast<int64_t>(std::llround(static_cast<double>(cap_total) * hw_share * hw_bonus)));
    ch_hw = std::min(ch_hw, cap_total);
    int64_t rem = cap_total - ch_hw;

    int64_t ch_fl = std::min(state.waiting_fleet, static_cast<int64_t>(std::llround(static_cast<double>(cap_total) * fl_share)));
    ch_fl = std::min(ch_fl, rem);
    rem -= ch_fl;

    int64_t ch_fx_raw = static_cast<int64_t>(std::llround(static_cast<double>(rem) * smart_defer));
    int64_t ch_fx = std::min(state.waiting_flexible, std::min(rem, ch_fx_raw));

    // Sisa slot tidak terpakai oleh flexible saat non-POL_2 dapat melayani antrean lain
    int64_t leftover = cap_total - (ch_hw + ch_fl + ch_fx);
    if (leftover > 0 && params.policy != 2 && params.policy != 8) {
        const int64_t extra_hw = std::min(leftover, state.waiting_highway - ch_hw);
        ch_hw += extra_hw;
        leftover -= extra_hw;
        const int64_t extra_fl = std::min(leftover, state.waiting_fleet - ch_fl);
        ch_fl += extra_fl;
    }

    const int64_t total_charged = ch_hw + ch_fl + ch_fx;
    state.waiting_highway -= ch_hw;
    state.waiting_fleet -= ch_fl;
    state.waiting_flexible -= ch_fx;
    state.last_charged = total_charged;
    state.last_charged_highway = ch_hw;
    state.ledger.charged_vehicle_unit += total_charged;

    // Pembatalan (balking): POL_1 harga dinamis menaikkan pembatalan saat harga tinggi
    const double balk_rate_mult = (params.policy == 1) ? (1.32 + 0.15 * input.price_signal) : 1.00;
    const int64_t b_hw = std::min(state.waiting_highway, static_cast<int64_t>(std::floor(static_cast<double>(state.waiting_highway) * 0.032 * balk_rate_mult)));
    const int64_t b_fl = std::min(state.waiting_fleet, static_cast<int64_t>(std::floor(static_cast<double>(state.waiting_fleet) * 0.025 * balk_rate_mult)));
    const int64_t b_fx = std::min(state.waiting_flexible, static_cast<int64_t>(std::floor(static_cast<double>(state.waiting_flexible) * 0.038 * balk_rate_mult)));

    state.waiting_highway -= b_hw;
    state.waiting_fleet -= b_fl;
    state.waiting_flexible -= b_fx;
    state.ledger.balked_vehicle_unit += (b_hw + b_fl + b_fx);

    state.ledger.final_waiting_vehicle_unit = state.waiting_highway + state.waiting_fleet + state.waiting_flexible;

    state.highway_wait_sum += static_cast<double>(state.waiting_highway);
    state.fleet_wait_sum += static_cast<double>(state.waiting_fleet);
    state.flexible_wait_sum += static_cast<double>(state.waiting_flexible);
    state.queue_wait_sum += static_cast<double>(state.ledger.final_waiting_vehicle_unit);

    const double base_gap = (params.policy == 7) ? (0.19 * input.noise_factor) : (0.13 * input.noise_factor);
    state.access_gap_accum += std::clamp(base_gap, 0.04, 0.85);
}

}  // namespace komorebi
