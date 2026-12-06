#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "materials.hpp"

namespace zunft {

constexpr std::size_t TOTAL_SCENARIOS =
    NUM_DISRUPTIONS * NUM_SCARC_REGIMES * NUM_SKILL_REGIMES *
    NUM_CAP_LEVELS * NUM_RULES * NUM_POLICIES; // 10*9*5*4*6*9 = 97,200

struct ScenarioSpec {
    std::size_t scenario_id = 0;
    DisruptionProfile disruption = DisruptionProfile::D0Nominal;
    ScarcityRegime scarc = ScarcityRegime::Scarc0Abundant;
    SkillRegime skill_reg = SkillRegime::Skill0FastShortLag;
    CapacityLevel cap = CapacityLevel::Cap0Tight;
    OperationRule rule = OperationRule::Rule0MostEndangeredFirst;
    PolicyId pol = PolicyId::Pol0Control;
    std::size_t placebo_label = 0;
};

struct ScenarioResult {
    std::size_t scenario_id = 0;
    int disruption = 0;
    int scarc = 0;
    int skill_reg = 0;
    int cap = 0;
    int rule = 0;
    int pol = 0;
    std::int64_t completed_work_unit = 0;
    std::int64_t deferred_loss_work_unit = 0;
    std::int64_t consumed_material_unit = 0;
    std::int64_t wasted_material_unit = 0;
    std::int64_t procured_material_unit = 0;
    std::int64_t applied_skill_hour_unit = 0;
    std::int64_t final_skill_hour_unit = 0;
    std::int64_t authenticity_loss_unit = 0;
    double median_wait_tick = 0.0;
    std::int64_t travel_hour_unit = 0;
    double backlog_clearance_ratio = 0.0;
    double median_recovery_tick = 0.0;
    std::int64_t material_ledger_residual = 0;
    std::int64_t skill_ledger_residual = 0;
    std::int64_t workload_ledger_residual = 0;
    std::size_t expected_pairs = 0;
    std::size_t observed_pairs = 0;
    std::size_t missing_pairs = 0;
    std::size_t self_pairs = 0;
    double pair_score_mean = 0.0;
    std::int64_t conservation_residual = 0;
};

ScenarioSpec decode_scenario(std::size_t idx);
std::vector<ScenarioSpec> build_all_scenarios();
std::vector<ScenarioSpec> build_small_scenarios();
std::vector<std::size_t> select_sample_indices();

std::string scenario_csv_header(bool include_scenario_col);
std::string scenario_csv_row(const ScenarioResult& r, bool include_scenario_col);

} // namespace zunft
