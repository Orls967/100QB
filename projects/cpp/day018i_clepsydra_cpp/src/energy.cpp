#include "energy.hpp"

#include <algorithm>
#include <cmath>

namespace clepsydra {

EnergyStepOut ScheduleEnergyStep(
    std::size_t tick,
    const ScenarioParams& sc,
    const Registry& reg,
    const std::array<double, NUM_CLUSTERS>& cluster_energy_shock,
    const DesalStepOut& desal_out,
    std::int64_t brine_process_energy,
    Xoshiro256Pp& rng,
    FederationState& state) {

    const CapacitySpec cap = capacity_spec(sc.cap_level);
    const double season_ang = static_cast<double>(tick) * 6.28318530717958647692 / 210.0;
    const double diurnal = std::max(0.0, std::sin(static_cast<double>(tick % 24) * 3.14159265 / 24.0));

    double renew_mult = 1.0;
    double grid_price = 1.0;
    switch (sc.energy_regime) {
        case 0: renew_mult = 0.70; grid_price = 0.75; break;
        case 1: renew_mult = 0.65; grid_price = 1.65; break;
        case 2: renew_mult = 0.55 + 0.95 * diurnal; grid_price = 1.15; break;
        case 3: renew_mult = (0.50 + 0.70 * diurnal) * rng.lognormal(0.0, 0.25); grid_price = 1.20; break;
        default: renew_mult = 0.85 * cluster_energy_shock[reg.eco_clusters[7]]; grid_price = 1.10; break;
    }

    if (sc.disruption == 3 && tick >= 100 && tick < 140) {
        grid_price *= 2.40; // D3_EnergyPriceSpike
    }
    if (sc.disruption == 5 && tick >= 300 && tick < 330) {
        renew_mult *= 0.30; // D5_PowerOutage
    }
    if (sc.disruption == 9 && tick >= 165 && tick < 195) {
        renew_mult *= 0.30; // D9_CompoundPeakOutage
    }

    const std::int64_t renew_gen = std::max<std::int64_t>(5, static_cast<std::int64_t>(std::round(
        static_cast<double>(cap.desal_cap) * 0.85 * renew_mult * rng.lognormal(0.0, 0.08))));

    const std::int64_t total_load = desal_out.desal_energy_req + desal_out.treatment_energy_req + brine_process_energy;
    std::int64_t avail_batt = state.battery_energy[10];
    const std::int64_t batt_cap = cap.battery_cap;

    std::int64_t grid_drawn = 0;
    std::int64_t curtailed = 0;

    if (renew_gen >= total_load) {
        const std::int64_t surplus = renew_gen - total_load;
        const std::int64_t space = std::max<std::int64_t>(0, batt_cap - avail_batt);
        const std::int64_t stored = std::min(surplus, space);
        avail_batt += stored;
        curtailed = surplus - stored;
    } else {
        std::int64_t deficit = total_load - renew_gen;
        const std::int64_t from_batt = std::min(deficit, avail_batt);
        avail_batt -= from_batt;
        deficit -= from_batt;
        grid_drawn = deficit;
    }
    state.battery_energy[10] = avail_batt;

    EnergyStepOut out{};
    out.renewable_energy = renew_gen;
    out.grid_energy = grid_drawn;
    out.consumed_energy = total_load;
    out.curtailed_energy = curtailed;
    out.energy_cost = static_cast<double>(grid_drawn) * grid_price + static_cast<double>(renew_gen) * 0.18 + 0.05 * std::abs(std::sin(season_ang));
    return out;
}

} // namespace clepsydra
