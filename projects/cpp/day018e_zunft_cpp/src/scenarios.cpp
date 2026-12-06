#include "scenarios.hpp"

#include <cstdio>
#include <sstream>
#include <stdexcept>

namespace zunft {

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
    const std::size_t skill_idx = rem % NUM_SKILL_REGIMES;
    rem /= NUM_SKILL_REGIMES;
    const std::size_t scarc_idx = rem % NUM_SCARC_REGIMES;
    rem /= NUM_SCARC_REGIMES;
    const std::size_t dis_idx = rem % NUM_DISRUPTIONS;

    ScenarioSpec spec;
    spec.scenario_id = idx;
    spec.disruption = static_cast<DisruptionProfile>(dis_idx);
    spec.scarc = static_cast<ScarcityRegime>(scarc_idx);
    spec.skill_reg = static_cast<SkillRegime>(skill_idx);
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
    for (std::size_t d = 0; d < NUM_DISRUPTIONS; ++d) {
        for (std::size_t m = 0; m < 3; ++m) {
            const std::size_t scarc = (m * 3 + d) % NUM_SCARC_REGIMES;
            const std::size_t skill = (m * 2 + d) % NUM_SKILL_REGIMES;
            const std::size_t cap = (m + d) % NUM_CAP_LEVELS;
            const std::size_t rule = (m * 2) % NUM_RULES;
            for (std::size_t p = 0; p < NUM_POLICIES; ++p) {
                const std::size_t idx =
                    ((((d * NUM_SCARC_REGIMES + scarc) * NUM_SKILL_REGIMES + skill) *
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
    for (std::size_t i = 0; i < 60; ++i) {
        out.push_back(i);
    }
    return out;
}

std::string scenario_csv_header(bool include_scenario_col) {
    std::ostringstream oss;
    if (include_scenario_col) {
        oss << "_scenario,";
    }
    oss << "scenario_id,disruption,scarc,skill_reg,cap,rule,pol,"
           "completed_work_unit,deferred_loss_work_unit,"
           "consumed_material_unit,wasted_material_unit,procured_material_unit,"
           "applied_skill_hour_unit,final_skill_hour_unit,authenticity_loss_unit,"
           "median_wait_tick,travel_hour_unit,backlog_clearance_ratio,median_recovery_tick,"
           "material_ledger_residual,skill_ledger_residual,workload_ledger_residual,"
           "expected_pairs,observed_pairs,missing_pairs,self_pairs,"
           "pair_score_mean,conservation_residual";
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
        "%zu,%d,%d,%d,%d,%d,%d,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%lld,%.6f,%lld,%.6f,%.6f,"
        "%lld,%lld,%lld,%zu,%zu,%zu,%zu,%.6f,%lld",
        r.scenario_id,
        r.disruption,
        r.scarc,
        r.skill_reg,
        r.cap,
        r.rule,
        r.pol,
        static_cast<long long>(r.completed_work_unit),
        static_cast<long long>(r.deferred_loss_work_unit),
        static_cast<long long>(r.consumed_material_unit),
        static_cast<long long>(r.wasted_material_unit),
        static_cast<long long>(r.procured_material_unit),
        static_cast<long long>(r.applied_skill_hour_unit),
        static_cast<long long>(r.final_skill_hour_unit),
        static_cast<long long>(r.authenticity_loss_unit),
        r.median_wait_tick,
        static_cast<long long>(r.travel_hour_unit),
        r.backlog_clearance_ratio,
        r.median_recovery_tick,
        static_cast<long long>(r.material_ledger_residual),
        static_cast<long long>(r.skill_ledger_residual),
        static_cast<long long>(r.workload_ledger_residual),
        r.expected_pairs,
        r.observed_pairs,
        r.missing_pairs,
        r.self_pairs,
        r.pair_score_mean,
        static_cast<long long>(r.conservation_residual));
    return std::string(buf);
}

} // namespace zunft
