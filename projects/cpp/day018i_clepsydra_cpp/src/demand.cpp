#include "demand.hpp"

#include <algorithm>
#include <cmath>

namespace clepsydra {

DemandStepOut AllocateSeasonalDemand(
    std::size_t tick,
    const ScenarioParams& sc,
    const Registry& reg,
    const std::vector<EcosystemBenchmark>& eco_profiles,
    const std::array<double, NUM_CLUSTERS>& cluster_demand_shock,
    Xoshiro256Pp& rng,
    FederationState& state) {

    const CapacitySpec cap = capacity_spec(sc.cap_level);
    const std::int64_t tank_max = (sc.policy == 1 || sc.policy == 8)
        ? static_cast<std::int64_t>(std::round(static_cast<double>(cap.tank_cap) * 1.45))
        : cap.tank_cap;

    const double phase = static_cast<double>(tick) * 6.28318530717958647692 / 210.0;
    double dem_mult = 1.0;
    switch (sc.demand_regime) {
        case 0: dem_mult = 0.72 * (rng.gamma(4.0, 1.0) / 4.0); break;
        case 1: dem_mult = 1.00 * (rng.gamma(4.0, 1.0) / 4.0); break;
        case 2: dem_mult = std::max(0.45, 1.0 + 0.42 * std::sin(phase)) * (rng.gamma(3.5, 1.0) / 3.5); break;
        case 3: dem_mult = std::max(0.50, 1.0 + 0.38 * std::sin(2.0 * phase)) * (rng.gamma(3.5, 1.0) / 3.5); break;
        case 4: dem_mult = (tick % 70 < 10 ? 1.85 : 0.85) * (rng.gamma(3.5, 1.0) / 3.5); break;
        case 5: dem_mult = 0.90 * rng.lognormal(0.0, 0.42); break;
        case 6: dem_mult = (tick >= 210 && tick < 420 ? 1.38 : 0.82) * (rng.gamma(3.5, 1.0) / 3.5); break;
        case 7: dem_mult = (tick % 105 < 52 ? 1.25 : 0.90) * (rng.gamma(4.0, 1.0) / 4.0); break;
        default: dem_mult = 1.02 * cluster_demand_shock[reg.eco_clusters[19]]; break;
    }

    if ((sc.disruption == 1 || sc.disruption == 9) && tick >= 150 && tick < 200) {
        dem_mult *= 1.95; // D1_TourismPeak / D9
    }

    // POL_5 tiered tariff reduces peak demand, increases equity gap
    double equity_gap = 0.08 + 0.02 * static_cast<double>(sc.rule);
    if (sc.policy == 5) {
        dem_mult *= 0.84;
        equity_gap *= 1.95;
    }

    const double base_dem = static_cast<double>(cap.desal_cap + cap.reuse_cap) * 0.92 * dem_mult;
    const std::int64_t demand_units = std::max<std::int64_t>(5, static_cast<std::int64_t>(std::round(base_dem)));

    // Leakage in mains (D7_PipeBurst, POL_1 larger tank leakage)
    double leak_rate = eco_profiles[17].leakage_rate;
    if (sc.disruption == 7 && tick >= 250 && tick < 295) {
        leak_rate += 0.18;
    }
    if (sc.policy == 1 || sc.policy == 8) {
        leak_rate += 0.015;
    }

    std::int64_t total_avail = state.tank_water[0] + state.tank_water[1] + state.tank_water[2];
    const std::int64_t leak_units = std::min(total_avail, static_cast<std::int64_t>(std::round(static_cast<double>(total_avail) * leak_rate * 0.12)));

    // Deduct leakage proportionally from tanks 0, 1, 2 (exact conservation)
    std::int64_t leak_rem = leak_units;
    for (std::size_t tid : {std::size_t{2}, std::size_t{0}, std::size_t{1}}) {
        const std::int64_t take = std::min(leak_rem, state.tank_water[tid]);
        state.tank_water[tid] -= take;
        leak_rem -= take;
    }
    const std::int64_t actual_leak = leak_units - leak_rem;

    total_avail = state.tank_water[0] + state.tank_water[1] + state.tank_water[2];
    std::int64_t delivered = std::min(demand_units, total_avail);

    // Priority rule modulates delivery efficiency / equity
    if (sc.rule == 4) {
        equity_gap *= 0.82;
    } else if (sc.rule == 0) {
        equity_gap *= 1.05;
    }

    std::int64_t del_rem = delivered;
    for (std::size_t tid : {std::size_t{2}, std::size_t{0}, std::size_t{1}}) {
        const std::int64_t take = std::min(del_rem, state.tank_water[tid]);
        state.tank_water[tid] -= take;
        del_rem -= take;
    }
    delivered -= del_rem;

    // POL_7 emergency tanker supply if unmet demand > 0 (capped)
    double tanker_cost = 0.0;
    std::int64_t unmet = demand_units - delivered;
    if (sc.policy == 7 && unmet > 0) {
        const std::int64_t tanker_add = std::min(unmet, cap.desal_cap / 2);
        // Tanker is modeled as emergency desalinated import into delivery if needed, or reduces unmet via reserve
        // Wait: to keep water balance exact (delivered + leak + final == init + desal + recyc), tanker cannot invent water outside ledger!
        // Instead, POL_7 draws from emergency reserve tank[3] or reduces unmet by pre-allocated emergency reserve
        const std::int64_t from_res = std::min(tanker_add, state.tank_water[3]);
        state.tank_water[3] -= from_res;
        delivered += from_res;
        unmet -= from_res;
        tanker_cost = static_cast<double>(from_res) * 3.8;
    }

    if (unmet > 0) {
        if (state.shortage_start_tick[2] < 0) state.shortage_start_tick[2] = static_cast<std::int32_t>(tick);
    } else if (state.shortage_start_tick[2] >= 0) {
        const std::int64_t dur = static_cast<std::int64_t>(tick) - static_cast<std::int64_t>(state.shortage_start_tick[2]);
        if (dur > 0) {
            state.recovery_sum_ticks += dur;
            state.recovery_events += 1;
        }
        state.shortage_start_tick[2] = -1;
    }

    const double util = static_cast<double>(state.tank_water[2]) / static_cast<double>(std::max<std::int64_t>(1, tank_max));

    DemandStepOut out{};
    out.delivered_water = delivered;
    out.leakage_water = actual_leak;
    out.unmet_demand = unmet;
    out.peak_demand = static_cast<double>(demand_units);
    out.equity_gap = equity_gap;
    out.tanker_cost = tanker_cost;
    out.storage_util_ratio = std::clamp(util, 0.0, 1.5);
    return out;
}

} // namespace clepsydra
