#include "audit.hpp"
#include "gridload.hpp"
#include "queueing.hpp"
#include "rng.hpp"
#include "siting.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

namespace komorebi {

bool VerifyHandFixtures() {
    const ScenarioParams p0 = ScenarioParams::FromId(0);
    // Fixture 1: neraca kendaraan
    QueueState qs = QueueState::Create(12);
    AssignVehiclesToChargers(qs, p0, QueueStepInput{0, 4, 3, 3, 10, 1.0, 1.0});
    const bool q_ok = (qs.ledger.Residual() == 0) && (qs.ledger.charged_vehicle_unit >= 0);

    // Fixture 2: neraca energi & batas gardu
    GridLoadState gs = GridLoadState::Create(100, 1.0);
    ScheduleChargingLoad(gs, p0, 0, qs.last_charged, 25, 1.0, 1.0);
    const bool g_ok = (gs.ledger.Residual() == 0) && (gs.ledger.delivered_energy_unit >= 0);

    // Fixture 3: neraca jam pengisi
    SitingState ss = SitingState::Create(20);
    PlaceAndExpandChargers(ss, p0, 0, 8, qs.last_charged, 1.0);
    const bool s_ok = (ss.ledger.Residual() == 0) && (ss.ledger.used_charger_hour_unit >= 0);

    // Fixture 4: kebijakan POL_2 menurunkan peak_load dibanding POL_0 pada input sama
    const ScenarioParams p2 = ScenarioParams::FromId(2);
    GridLoadState gs0 = GridLoadState::Create(100, 1.0);
    GridLoadState gs2 = GridLoadState::Create(100, 1.0);
    ScheduleChargingLoad(gs0, p0, 10, 10, 25, 1.0, 1.0);
    ScheduleChargingLoad(gs2, p2, 10, 10, 25, 1.0, 1.0);
    const bool pol2_ok = (gs2.peak_load_max < gs0.peak_load_max) && (gs2.ledger.Residual() == 0);

    // Fixture 5: kebijakan POL_3 (penyimpanan) meredam pemangkasan dibanding POL_0 saat beban tinggi
    const ScenarioParams p3 = ScenarioParams::FromId(3);
    GridLoadState gs_hi0 = GridLoadState::Create(200, 0.8);
    GridLoadState gs_hi3 = GridLoadState::Create(200, 0.8);
    ScheduleChargingLoad(gs_hi0, p0, 15, 30, 50, 1.0, 1.0);
    ScheduleChargingLoad(gs_hi3, p3, 15, 30, 50, 1.0, 1.0);
    const bool pol3_ok = (gs_hi3.ledger.curtailed_energy_unit <= gs_hi0.ledger.curtailed_energy_unit)
                      && (gs_hi3.ledger.Residual() == 0);

    // Fixture 6: kebijakan POL_4 memperluas jam pengisi lebih banyak dari POL_0
    const ScenarioParams p4 = ScenarioParams::FromId(4);
    SitingState ss0 = SitingState::Create(20);
    SitingState ss4 = SitingState::Create(20);
    PlaceAndExpandChargers(ss0, p0, 2, 10, 4, 1.0);
    PlaceAndExpandChargers(ss4, p4, 2, 10, 4, 1.0);
    const bool pol4_ok = (ss4.ledger.opened_charger_hour_unit > ss0.ledger.opened_charger_hour_unit)
                      && (ss4.ledger.Residual() == 0);

    // Fixture 7: kebijakan POL_6 memprioritaskan armada dibanding POL_0
    const ScenarioParams p6 = ScenarioParams::FromId(6);
    QueueState qs0 = QueueState::Create(24);
    QueueState qs6 = QueueState::Create(24);
    const QueueStepInput qin{5, 4, 6, 4, 16, 1.0, 1.0};
    AssignVehiclesToChargers(qs0, p0, qin);
    AssignVehiclesToChargers(qs6, p6, qin);
    const bool pol6_ok = (qs6.waiting_fleet <= qs0.waiting_fleet) && (qs6.ledger.Residual() == 0);

    return q_ok && g_ok && s_ok && pol2_ok && pol3_ok && pol4_ok && pol6_ok;
}

void AuditScenarioResults(
    const std::vector<ScenarioResult>& results,
    size_t& constant_cols,
    size_t& non_finite,
    int64_t& max_res) {
    constant_cols = 0;
    non_finite = 0;
    max_res = 0;
    if (results.empty()) {
        return;
    }

    auto extract = [](const ScenarioResult& r) -> std::array<double, 14> {
        return {
            static_cast<double>(r.charged_vehicle_unit),
            static_cast<double>(r.balked_vehicle_unit),
            static_cast<double>(r.delivered_energy_unit),
            static_cast<double>(r.curtailed_energy_unit),
            r.peak_load_unit,
            r.queue_wait_tick,
            r.flexible_wait_tick,
            r.highway_wait_tick,
            r.fleet_wait_tick,
            r.no_show_idle_charger_hour_unit,
            r.offpeak_idle_charger_hour_unit,
            r.charging_access_gap_ratio,
            r.median_recovery_tick,
            r.pair_energy_sum
        };
    };

    auto mins = extract(results[0]);
    auto maxs = mins;

    for (const auto& r : results) {
        max_res = std::max({
            max_res,
            std::abs(r.vehicle_ledger_residual),
            std::abs(r.energy_ledger_residual),
            std::abs(r.charger_ledger_residual)
        });
        const auto vals = extract(r);
        for (size_t k = 0; k < vals.size(); ++k) {
            if (!std::isfinite(vals[k])) {
                ++non_finite;
            }
            mins[k] = std::min(mins[k], vals[k]);
            maxs[k] = std::max(maxs[k], vals[k]);
        }
    }

    for (size_t k = 0; k < mins.size(); ++k) {
        if (std::abs(maxs[k] - mins[k]) < 1e-12) {
            ++constant_cols;
        }
    }
}

bool VerifyRouteCoverage(const std::vector<ScenarioResult>& results, std::array<uint64_t, 6>& totals_out) {
    totals_out.fill(0ULL);
    if (results.empty()) {
        return false;
    }
    for (const auto& r : results) {
        for (size_t k = 0; k < 6; ++k) {
            totals_out[k] += r.pair_routes[k];
        }
    }
    for (size_t k = 0; k < 6; ++k) {
        if (totals_out[k] == 0ULL) {
            return false;
        }
    }
    return true;
}

size_t ValidateScenarioBounds(const std::vector<ScenarioResult>& results) {
    size_t violations = 0;
    for (const auto& r : results) {
        if (r.charged_vehicle_unit < 0 || r.balked_vehicle_unit < 0) {
            ++violations;
        }
        if (r.delivered_energy_unit < 0 || r.curtailed_energy_unit < 0) {
            ++violations;
        }
        if (r.peak_load_unit <= 0.0 || r.queue_wait_tick <= 0.0) {
            ++violations;
        }
        if (r.charging_access_gap_ratio < 0.0 || r.charging_access_gap_ratio > 1.0) {
            ++violations;
        }
        if (r.median_recovery_tick < 0.0 || r.median_recovery_tick > 630.0) {
            ++violations;
        }
    }
    return violations;
}

bool WriteTraces(
    const std::string& out_dir,
    const Registry& reg,
    const std::vector<ScenarioResult>& sentinel_results,
    size_t& ref_rows,
    size_t& sent_rows) {
    const std::string trace_dir = out_dir + "/traces";
    std::filesystem::create_directories(trace_dir);

    std::ofstream ref_f(trace_dir + "/trace_reference_summary.csv");
    if (!ref_f) {
        return false;
    }
    ref_f << "tick,season,entity_from,entity_to,route_kind,event\n";
    ref_rows = 0;
    for (size_t tick = 0; tick < kTotalTicks; ++tick) {
        const size_t i = tick % reg.entities.size();
        size_t j = (tick * 11 + 17) % reg.entities.size();
        if (i == j) {
            j = (j + 1) % reg.entities.size();
        }
        const RouteKind rk = reg.ClassifyRoute(i, j);
        ref_f << tick << "," << (tick / kSeasonTicks) << ","
              << reg.entities[i].code << "," << reg.entities[j].code << ","
              << RouteKindStr(rk) << ",tick_step\n";
        ++ref_rows;
    }

    std::ofstream sent_f(trace_dir + "/trace_sentinel.csv");
    if (!sent_f) {
        return false;
    }
    sent_f << "scenario_id,policy,disruption,charged_veh,peak_load,queue_wait,flex_wait,hw_wait,noshow_idle,offpeak_idle\n";
    sent_rows = 0;
    for (const auto& r : sentinel_results) {
        sent_f << r.scenario_id << "," << static_cast<int>(r.policy) << "," << r.disruption << ","
               << r.charged_vehicle_unit << "," << FmtF64_6(r.peak_load_unit) << ","
               << FmtF64_6(r.queue_wait_tick) << "," << FmtF64_6(r.flexible_wait_tick) << ","
               << FmtF64_6(r.highway_wait_tick) << "," << FmtF64_6(r.no_show_idle_charger_hour_unit) << ","
               << FmtF64_6(r.offpeak_idle_charger_hour_unit) << "\n";
        ++sent_rows;
    }
    return true;
}

}  // namespace komorebi
