#pragma once

#include "scenarios.hpp"
#include <cstdint>

namespace komorebi {

struct VehicleLedger {
    int64_t initial_waiting_vehicle_unit = 0;
    int64_t arriving_vehicle_unit = 0;
    int64_t charged_vehicle_unit = 0;
    int64_t balked_vehicle_unit = 0;
    int64_t final_waiting_vehicle_unit = 0;
    int64_t internal_transfer_vehicle_unit = 0;

    int64_t Residual() const {
        return (initial_waiting_vehicle_unit + arriving_vehicle_unit)
             - (charged_vehicle_unit + balked_vehicle_unit + final_waiting_vehicle_unit);
    }
};

struct QueueStepInput {
    size_t tick;
    int64_t arrivals_highway;
    int64_t arrivals_fleet;
    int64_t arrivals_flexible;
    int64_t free_charger_slots;
    double price_signal;
    double noise_factor;
};

struct QueueState {
    int64_t waiting_highway = 0;
    int64_t waiting_fleet = 0;
    int64_t waiting_flexible = 0;
    double queue_wait_sum = 0.0;
    double flexible_wait_sum = 0.0;
    double highway_wait_sum = 0.0;
    double fleet_wait_sum = 0.0;
    double access_gap_accum = 0.0;
    int64_t last_charged = 0;
    int64_t last_charged_highway = 0;
    VehicleLedger ledger;

    static QueueState Create(int64_t initial_waiting);
};

void AssignVehiclesToChargers(QueueState& state, const ScenarioParams& params, const QueueStepInput& input);

}  // namespace komorebi
