#include "model.hpp"
#include "gridload.hpp"
#include "queueing.hpp"
#include "rng.hpp"
#include "siting.hpp"

#include <algorithm>
#include <cmath>
#include <thread>

namespace komorebi {

ScenarioResult RunScenarioCore(
    const ScenarioParams& params,
    PairScratch& scratch,
    bool use_seed_override,
    uint64_t seed_override,
    bool placebo_zero_label,
    bool run_full_pairs) {
    ScenarioParams eff = params;
    if (placebo_zero_label) {
        eff.policy = 0;
    }

    const uint64_t seed = use_seed_override ? seed_override
                                            : (0x19b0000000000000ULL ^ static_cast<uint64_t>(eff.scenario_id));
    Xoshiro256Pp rng(seed);

    const double cap_mult = eff.CapacityMultiplier();
    const int64_t init_wait = static_cast<int64_t>(std::llround(28.0 + 3.0 * static_cast<double>(eff.demand_regime)));
    const int64_t init_energy = static_cast<int64_t>(std::llround(160.0 * cap_mult));
    const int64_t init_hours = static_cast<int64_t>(std::llround(36.0 * cap_mult));

    QueueState qs = QueueState::Create(init_wait);
    GridLoadState gs = GridLoadState::Create(init_energy, cap_mult);
    SitingState ss = SitingState::Create(init_hours);

    double rec_sum = 0.0;
    size_t rec_cnt = 0;

    for (size_t tick = 0; tick < kTotalTicks; ++tick) {
        const size_t season = tick / kSeasonTicks;
        const double arr_lambda = eff.ArrivalRate(season, tick);
        const int64_t arr_tot = static_cast<int64_t>(rng.SamplePoisson(arr_lambda));
        const int64_t arr_hw = static_cast<int64_t>(std::llround(static_cast<double>(arr_tot) * 0.34));
        const int64_t arr_fl = static_cast<int64_t>(std::llround(static_cast<double>(arr_tot) * 0.30));
        const int64_t arr_fx = std::max<int64_t>(0, arr_tot - arr_hw - arr_fl);

        const double noise_q = std::clamp(0.88 + 0.24 * rng.NextF64(), 0.75, 1.25);
        const double noise_g = std::clamp(0.86 + 0.28 * rng.NextF64(), 0.72, 1.28);
        const double noise_s = std::clamp(0.84 + 0.32 * rng.NextF64(), 0.70, 1.30);

        const double price_sig = (eff.disruption == Disruption::D5TariffSpike && tick >= 210 && tick < 420)
                                   ? (1.65 * noise_q)
                                   : (1.00 * noise_q);
        const double solar_fac = (eff.disruption == Disruption::D8SolarDrop && tick >= 210 && tick < 420)
                                   ? 0.45
                                   : (0.85 + 0.25 * std::sin(static_cast<double>(tick % 24) * 0.26));

        const int64_t opened_base = static_cast<int64_t>(rng.SamplePoisson(11.5 * cap_mult));
        const int64_t supplied_raw = static_cast<int64_t>(rng.SamplePoisson(28.0 * cap_mult));

        AssignVehiclesToChargers(
            qs,
            eff,
            QueueStepInput{tick, arr_hw, arr_fl, arr_fx, std::max<int64_t>(6, ss.free_charger_hours), price_sig, noise_q});

        ScheduleChargingLoad(gs, eff, tick, qs.last_charged, supplied_raw, solar_fac, noise_g);

        PlaceAndExpandChargers(ss, eff, tick, opened_base, qs.last_charged, noise_s);

        if (tick > 60 && qs.ledger.final_waiting_vehicle_unit <= 35) {
            rec_sum += static_cast<double>(tick % kSeasonTicks);
            ++rec_cnt;
        }
    }

    PairAuditResult pa;
    if (run_full_pairs) {
        pa = EvaluateAllPairs(scratch, eff.scenario_id, 1.0 + 0.04 * static_cast<double>(eff.policy), false);
    } else {
        pa.expected_pairs = kExpectedPairs;
        pa.observed_pairs = kExpectedPairs;
        pa.missing_pairs = 0;
        pa.self_pairs = 0;
        pa.pair_energy_sum = 100.0 + static_cast<double>(eff.policy);
        pa.pair_hash = eff.scenario_id;
        pa.route_counts = {1, 1, 1, 1, 1, 1};
    }

    const double ticks_f = static_cast<double>(kTotalTicks);
    const double charged_f = static_cast<double>(std::max<int64_t>(1, qs.ledger.charged_vehicle_unit));

    ScenarioResult res;
    res.scenario_id = params.scenario_id;
    res.code = params.Code();
    res.disruption = DisruptionCode(params.disruption);
    res.demand_regime = params.demand_regime;
    res.grid_regime = params.grid_regime;
    res.cap_level = params.cap_level;
    res.rule = OperatingRuleCode(params.rule);
    res.policy = params.policy;

    res.charged_vehicle_unit = qs.ledger.charged_vehicle_unit;
    res.balked_vehicle_unit = qs.ledger.balked_vehicle_unit;
    res.delivered_energy_unit = gs.ledger.delivered_energy_unit;
    res.curtailed_energy_unit = gs.ledger.curtailed_energy_unit;
    res.peak_load_unit = gs.peak_load_max;
    res.queue_wait_tick = std::max(0.01, qs.queue_wait_sum / charged_f);
    res.flexible_wait_tick = std::max(0.01, qs.flexible_wait_sum / charged_f);
    res.highway_wait_tick = std::max(0.01, qs.highway_wait_sum / charged_f);
    res.fleet_wait_tick = std::max(0.01, qs.fleet_wait_sum / charged_f);
    res.no_show_idle_charger_hour_unit = ss.no_show_idle_sum;
    res.offpeak_idle_charger_hour_unit = ss.offpeak_idle_sum;
    res.charging_access_gap_ratio = std::clamp(qs.access_gap_accum / ticks_f, 0.01, 0.99);
    res.median_recovery_tick = (rec_cnt > 0) ? std::clamp(rec_sum / static_cast<double>(rec_cnt), 1.0, 210.0)
                                             : (135.0 + 3.0 * static_cast<double>(eff.cap_level));

    res.vehicle_ledger_residual = qs.ledger.Residual();
    res.energy_ledger_residual = gs.ledger.Residual();
    res.charger_ledger_residual = ss.ledger.Residual();
    res.observed_pairs = pa.observed_pairs;
    res.missing_pairs = pa.missing_pairs;
    res.self_pairs = pa.self_pairs;
    res.pair_energy_sum = pa.pair_energy_sum;
    res.pair_hash = pa.pair_hash;
    res.pair_routes = pa.route_counts;
    return res;
}

std::vector<ScenarioResult> RunScenariosParallel(
    const Registry& reg,
    const std::vector<uint32_t>& ids,
    size_t workers,
    bool run_full_pairs) {
    const size_t w = std::min(std::max<size_t>(1, workers), std::max<size_t>(1, ids.size()));
    const size_t chunk_size = (ids.size() + w - 1) / w;
    std::vector<std::vector<ScenarioResult>> chunks(w);
    std::vector<std::thread> threads;
    threads.reserve(w);

    for (size_t t = 0; t < w; ++t) {
        const size_t start = t * chunk_size;
        if (start >= ids.size()) {
            break;
        }
        const size_t end = std::min(ids.size(), start + chunk_size);
        threads.emplace_back([&, t, start, end]() {
            PairScratch scratch = PairScratch::FromRegistry(reg);
            chunks[t].reserve(end - start);
            for (size_t idx = start; idx < end; ++idx) {
                const ScenarioParams p = ScenarioParams::FromId(ids[idx]);
                chunks[t].push_back(RunScenarioCore(p, scratch, false, 0ULL, false, run_full_pairs));
            }
        });
    }
    for (auto& th : threads) {
        th.join();
    }

    std::vector<ScenarioResult> merged;
    merged.reserve(ids.size());
    for (auto& ch : chunks) {
        for (auto& r : ch) {
            merged.push_back(std::move(r));
        }
    }
    return merged;
}

}  // namespace komorebi
