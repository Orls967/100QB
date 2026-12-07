#pragma once

#include "scenarios.hpp"
#include <cstdint>

namespace komorebi {

struct EnergyLedger {
    int64_t initial_available_energy_unit = 0;
    int64_t supplied_energy_unit = 0;
    int64_t delivered_energy_unit = 0;
    int64_t curtailed_energy_unit = 0;
    int64_t final_available_energy_unit = 0;

    int64_t Residual() const {
        return (initial_available_energy_unit + supplied_energy_unit)
             - (delivered_energy_unit + curtailed_energy_unit + final_available_energy_unit);
    }
};

struct GridLoadState {
    int64_t available_energy = 0;
    double peak_load_max = 0.0;
    double peak_load_sum = 0.0;
    double storage_charge = 0.0;
    EnergyLedger ledger;

    static GridLoadState Create(int64_t initial_energy, double cap_mult);
};

void ScheduleChargingLoad(
    GridLoadState& state,
    const ScenarioParams& params,
    size_t tick,
    int64_t charged_vehicles,
    int64_t supplied_raw,
    double solar_factor,
    double noise_factor);

}  // namespace komorebi
