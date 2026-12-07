#include "desal.hpp"

#include <algorithm>
#include <cmath>

namespace clepsydra {

void FederationState::reset(std::int64_t init_water_per_eco, std::int64_t init_energy_per_eco, std::int64_t init_brine_per_eco) {
    tank_water.fill(init_water_per_eco);
    battery_energy.fill(init_energy_per_eco);
    brine_stock.fill(init_brine_per_eco);
    fouling_factor.fill(1.0);
    shortage_start_tick.fill(-1);
    recovery_sum_ticks = 0;
    recovery_events = 0;
    pending_renewable_desal = 0;
}

DesalStepOut ProduceAndStoreWater(
    std::size_t tick,
    const ScenarioParams& sc,
    const Registry& reg,
    const std::vector<EcosystemBenchmark>& eco_profiles,
    Xoshiro256Pp& rng,
    FederationState& state) {

    const CapacitySpec cap = capacity_spec(sc.cap_level);
    const std::int64_t tank_max = (sc.policy == 1 || sc.policy == 8)
        ? static_cast<std::int64_t>(std::round(static_cast<double>(cap.tank_cap) * 1.45))
        : cap.tank_cap;

    // Beta distribution for membrane recovery ratio
    double recovery_beta = rng.beta(4.5, 5.5);
    if (sc.disruption == 4 && tick >= 210 && tick < 420) {
        recovery_beta *= 0.72; // D4_MembraneFouling
    }
    if (sc.policy == 6) {
        if (tick % 30 < 3) {
            recovery_beta *= 0.65; // Preventive maintenance downtime
        } else {
            recovery_beta = std::min(0.68, recovery_beta * 1.12);
        }
    }

    // Rain & aquifer contribution (affected by D2_DroughtRainFail)
    double rain_mult = 1.0;
    if (sc.disruption == 2 && tick >= 210 && tick < 420) {
        rain_mult = 0.40;
    }

    // Renewable availability signal for POL_3
    const double season_ang = static_cast<double>(tick) * 6.28318530717958647692 / 210.0;
    const double diurnal_solar = std::max(0.0, std::sin(static_cast<double>(tick % 24) * 3.14159265 / 24.0));
    const double renew_signal = 0.55 + 0.45 * diurnal_solar + 0.15 * std::cos(season_ang);

    DesalStepOut out{};

    // Recycled water production (POL_2 or POL_8 expands reuse; D8_QualityEvent closes reuse for 40 ticks)
    const bool reuse_closed = (sc.disruption == 8 && tick >= 360 && tick < 400);
    std::int64_t r_to_1 = 0;
    std::int64_t r_to_2 = 0;
    if (!reuse_closed) {
        double reuse_mult = (sc.policy == 2 || sc.policy == 8) ? 2.15 : 1.0;
        if (sc.policy == 8) reuse_mult *= 0.90; // Shared budget constraint
        const std::int64_t r_cap = static_cast<std::int64_t>(std::round(static_cast<double>(cap.reuse_cap) * reuse_mult));
        const double r_noise = rng.lognormal(0.0, 0.10);
        const std::int64_t raw_rec = std::max<std::int64_t>(1, static_cast<std::int64_t>(std::round(static_cast<double>(r_cap) * 0.75 * r_noise * eco_profiles[1].reuse_mult)));
        const std::int64_t cap1 = std::max<std::int64_t>(0, tank_max - state.tank_water[1]);
        const std::int64_t cap2 = std::max<std::int64_t>(0, tank_max - state.tank_water[2]);
        r_to_1 = std::min(raw_rec / 2, cap1);
        r_to_2 = std::min(raw_rec - (raw_rec / 2), cap2);
    }
    const std::int64_t total_recycled = r_to_1 + r_to_2;
    out.recycled_water = total_recycled;
    out.treatment_energy_req = static_cast<std::int64_t>(std::round(static_cast<double>(total_recycled) * ((sc.policy == 2 || sc.policy == 8) ? 0.52 : 0.45)));

    state.tank_water[1] += r_to_1;
    state.tank_water[2] += r_to_2;

    // Desalination across SeaPlants / MembraneTrains (eco 0, 5)
    double desal_scale = 1.0;
    if (sc.policy == 2 || sc.policy == 8) {
        // Reuse offsets desalination demand
        desal_scale *= 0.80;
    }
    if (sc.policy == 3 && renew_signal < 0.75) {
        // POL_3 defers desalination when renewable output is low
        desal_scale *= 0.62;
    }

    const std::int64_t head_room = std::max<std::int64_t>(0, tank_max - state.tank_water[2]) +
                                   std::max<std::int64_t>(0, tank_max - state.tank_water[0]);
    const double d_noise = rng.lognormal(0.0, 0.09);
    const std::int64_t raw_desal = static_cast<std::int64_t>(std::round(
        static_cast<double>(cap.desal_cap) * desal_scale * (0.65 + 0.55 * recovery_beta) * rain_mult * d_noise * eco_profiles[0].desal_mult));
    const std::int64_t desal = std::max<std::int64_t>(0, std::min(raw_desal, head_room + cap.desal_cap / 3));

    out.desalinated_water = desal;
    // Brine produced is inverse to recovery ratio
    const double brine_ratio = std::clamp((1.0 - recovery_beta) / std::max(0.20, recovery_beta), 0.35, 1.80);
    out.produced_brine = static_cast<std::int64_t>(std::round(static_cast<double>(desal) * brine_ratio));
    out.desal_energy_req = static_cast<std::int64_t>(std::round(static_cast<double>(desal) * 1.15 * reg.soa.energy_intensity[0]));

    // Distribute desalinated water to SeaPlants (0) and IslandTanks (2)
    const std::int64_t d_to_0 = desal / 3;
    const std::int64_t d_to_2 = desal - d_to_0;
    state.tank_water[0] += d_to_0;
    state.tank_water[2] += d_to_2;
    state.brine_stock[11] += out.produced_brine;

    return out;
}

} // namespace clepsydra
