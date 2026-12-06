#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace gye {

constexpr std::size_t NUM_DISRUPTIONS = 10;
constexpr std::size_t NUM_HAZ_REGIMES = 9;
constexpr std::size_t NUM_MEMB_REGIMES = 5;
constexpr std::size_t NUM_CAP_LEVELS = 4;
constexpr std::size_t NUM_PAYOUT_RULES = 6;
constexpr std::size_t NUM_POLICIES = 9;
constexpr std::size_t FULL_SCENARIO_COUNT =
    NUM_DISRUPTIONS * NUM_HAZ_REGIMES * NUM_MEMB_REGIMES * NUM_CAP_LEVELS * NUM_PAYOUT_RULES * NUM_POLICIES;

struct ScenarioSpec {
    std::size_t id = 0;
    std::size_t disruption = 0;
    std::size_t haz_regime = 0;
    std::size_t memb_regime = 0;
    std::size_t cap_level = 0;
    std::size_t payout_rule = 0;
    std::size_t pol = 0;
    std::uint64_t seed = 0;
    bool placebo_mode = false;
    std::size_t placebo_label = 0;
};

struct ScenarioResult {
    std::size_t scenario_id = 0;
    std::size_t disruption = 0;
    std::size_t haz_regime = 0;
    std::size_t memb_regime = 0;
    std::size_t cap_level = 0;
    std::size_t payout_rule = 0;
    std::size_t pol = 0;

    std::size_t expected_pairs = 0;
    std::size_t observed_pairs = 0;
    std::size_t missing_pairs = 0;
    std::size_t self_pairs = 0;

    std::int64_t initial_reserve_fund_unit = 0;
    std::int64_t premium_collected_fund_unit = 0;
    std::int64_t reinsurance_received_fund_unit = 0;
    std::int64_t claims_paid_fund_unit = 0;
    std::int64_t admin_cost_fund_unit = 0;
    std::int64_t reinsurance_premium_paid_fund_unit = 0;
    std::int64_t final_reserve_fund_unit = 0;
    std::int64_t reserve_depletion_unit = 0;

    std::int64_t initial_open_claim_unit = 0;
    std::int64_t filed_claim_unit = 0;
    std::int64_t paid_claim_unit = 0;
    std::int64_t denied_claim_unit = 0;
    std::int64_t final_open_claim_unit = 0;

    std::int64_t initial_insured_value_unit = 0;
    std::int64_t enrolled_value_unit = 0;
    std::int64_t withdrawn_value_unit = 0;
    std::int64_t expired_value_unit = 0;
    std::int64_t final_insured_value_unit = 0;

    std::int64_t member_exit_unit = 0;
    std::int64_t basis_risk_gap_unit = 0;
    double median_payout_delay_tick = 0.0;
    double solvency_ratio = 0.0;
    double loss_correlation_index = 0.0;
    double insured_value_retention_ratio = 0.0;
    double median_recovery_tick = 0.0;
    double pair_score_mean = 0.0;
    std::int64_t max_ledger_residual = 0;
};

std::vector<ScenarioSpec> build_all_scenarios();
std::vector<ScenarioSpec> build_small_scenarios();
std::vector<std::size_t> select_sample_indices();
std::string scenario_csv_header(bool include_scenario_col);
std::string scenario_csv_row(const ScenarioResult& r, bool include_scenario_col);

} // namespace gye
