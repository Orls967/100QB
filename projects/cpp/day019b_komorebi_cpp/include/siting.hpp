#pragma once

#include "scenarios.hpp"
#include <cstdint>

namespace komorebi {

struct ChargerHourLedger {
    int64_t initial_free_charger_hour_unit = 0;
    int64_t opened_charger_hour_unit = 0;
    int64_t used_charger_hour_unit = 0;
    int64_t idle_lost_charger_hour_unit = 0;
    int64_t final_free_charger_hour_unit = 0;

    int64_t Residual() const {
        return (initial_free_charger_hour_unit + opened_charger_hour_unit)
             - (used_charger_hour_unit + idle_lost_charger_hour_unit + final_free_charger_hour_unit);
    }
};

struct SitingState {
    int64_t free_charger_hours = 0;
    double no_show_idle_sum = 0.0;
    double offpeak_idle_sum = 0.0;
    ChargerHourLedger ledger;

    static SitingState Create(int64_t initial_free_hours);
};

void PlaceAndExpandChargers(
    SitingState& state,
    const ScenarioParams& params,
    size_t tick,
    int64_t opened_base,
    int64_t vehicles_charged,
    double noise_factor);

}  // namespace komorebi
