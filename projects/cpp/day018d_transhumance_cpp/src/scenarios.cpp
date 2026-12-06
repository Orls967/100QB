#include "scenarios.hpp"

#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace transhumance {

ScenarioSpec decode_scenario(std::size_t idx) {
    if (idx >= TOTAL_SCENARIOS) {
        throw std::out_of_range("scenario index out of range");
    }
    std::size_t rem = idx;
    const std::size_t pol_idx = rem % NUM_POLICIES;
    rem /= NUM_POLICIES;
    const std::size_t rule_idx = rem % NUM_RULES;
    rem /= NUM_RULES;
    const std::size_t cap_idx = rem % NUM_CAP_LEVELS;
    rem /= NUM_CAP_LEVELS;
    const std::size_t traf_idx = rem % NUM_TRAFFIC_REGIMES;
    rem /= NUM_TRAFFIC_REGIMES;
    const std::size_t migr_idx = rem % NUM_MIGR_REGIMES;
    rem /= NUM_MIGR_REGIMES;
    const std::size_t dis_idx = rem % NUM_DISRUPTIONS;

    ScenarioSpec spec;
    spec.scenario_id = idx;
    spec.disruption = static_cast<DisruptionProfile>(dis_idx);
    spec.migr = static_cast<MigrationRegime>(migr_idx);
    spec.traffic = static_cast<TrafficRegime>(traf_idx);
    spec.cap = static_cast<CapacityLevel>(cap_idx);
    spec.rule = static_cast<OperationRule>(rule_idx);
    spec.pol = static_cast<PolicyId>(pol_idx);
    spec.placebo_label = idx % 7;
    return spec;
}

std::vector<ScenarioSpec> build_all_scenarios() {
    std::vector<ScenarioSpec> out;
    out.reserve(TOTAL_SCENARIOS);
    for (std::size_t i = 0; i < TOTAL_SCENARIOS; ++i) {
        out.push_back(decode_scenario(i));
    }
    return out;
}

std::vector<ScenarioSpec> build_small_scenarios() {
    std::vector<ScenarioSpec> out;
    out.reserve(270);
    // Cover all 10 disruptions x 9 policies x 3 representative regime slices = 270 scenarios
    for (std::size_t d = 0; d < NUM_DISRUPTIONS; ++d) {
        for (std::size_t m = 0; m < 3; ++m) {
            const std::size_t migr = (m * 3 + d) % NUM_MIGR_REGIMES;
            const std::size_t traf = (m * 2 + d) % NUM_TRAFFIC_REGIMES;
            const std::size_t cap = (m + d) % NUM_CAP_LEVELS;
            const std::size_t rule = (m * 2) % NUM_RULES;
            for (std::size_t p = 0; p < NUM_POLICIES; ++p) {
                const std::size_t idx =
                    ((((d * NUM_MIGR_REGIMES + migr) * NUM_TRAFFIC_REGIMES + traf) *
                          NUM_CAP_LEVELS +
                      cap) *
                         NUM_RULES +
                     rule) *
                        NUM_POLICIES +
                    p;
                out.push_back(decode_scenario(idx));
            }
        }
    }
    return out;
}

std::vector<std::size_t> select_sample_indices() {
    std::vector<std::size_t> out;
    out.reserve(60);
    const std::size_t stride = (TOTAL_SCENARIOS - 1) / 59;
    for (std::size_t i = 0; i < 59; ++i) {
        out.push_back(i * stride);
    }
    out.push_back(TOTAL_SCENARIOS - 1);
    return out;
}

std::string scenario_csv_header(bool include_scenario_col) {
    std::ostringstream oss;
    if (include_scenario_col) {
        oss << "_scenario,";
    }
    oss << "scenario_id,disruption,migr,traffic,cap,rule,pol,"
           "migr_drive_mean,safe_crossing_unit,failed_crossing_unit,"
           "turned_back_crossing_unit,collision_death_unit,"
           "traffic_delay_tick_unit,traffic_diversion_unit,"
           "structure_util_ratio,habitat_connectivity_ratio,fragmentation_index,"
           "population_ledger_residual,crossing_ledger_residual,"
           "habitat_ledger_residual,expected_pairs,observed_pairs,"
           "missing_pairs,self_pairs,pair_score_mean,conservation_residual";
    return oss.str();
}

std::string scenario_csv_row(const ScenarioResult& r, bool include_scenario_col) {
    char buf[768];
    int pos = 0;
    if (include_scenario_col) {
        pos += std::snprintf(
            buf + pos, sizeof(buf) - static_cast<std::size_t>(pos),
            "%zu,", r.scenario_id);
    }
    std::snprintf(
        buf + pos, sizeof(buf) - static_cast<std::size_t>(pos),
        "%zu,%d,%d,%d,%d,%d,%d,%.6f,%lld,%lld,%lld,%lld,%lld,%lld,%.6f,%.6f,%.6f,"
        "%lld,%lld,%lld,%zu,%zu,%zu,%zu,%.6f,%lld",
        r.scenario_id,
        r.disruption,
        r.migr,
        r.traffic,
        r.cap,
        r.rule,
        r.pol,
        r.migr_drive_mean,
        static_cast<long long>(r.safe_crossing_unit),
        static_cast<long long>(r.failed_crossing_unit),
        static_cast<long long>(r.turned_back_crossing_unit),
        static_cast<long long>(r.collision_death_unit),
        static_cast<long long>(r.traffic_delay_tick_unit),
        static_cast<long long>(r.traffic_diversion_unit),
        r.structure_util_ratio,
        r.habitat_connectivity_ratio,
        r.fragmentation_index,
        static_cast<long long>(r.population_ledger_residual),
        static_cast<long long>(r.crossing_ledger_residual),
        static_cast<long long>(r.habitat_ledger_residual),
        r.expected_pairs,
        r.observed_pairs,
        r.missing_pairs,
        r.self_pairs,
        r.pair_score_mean,
        static_cast<long long>(r.conservation_residual));
    return std::string(buf);
}

} // namespace transhumance
