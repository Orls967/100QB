#pragma once

#include "boundary.hpp"
#include "budget.hpp"
#include "dispute.hpp"
#include "pairs.hpp"
#include "parcel.hpp"
#include "registry.hpp"
#include "rng.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace catasto {

constexpr int kNumDisturbances = 10;
constexpr int kNumClaimRegimes = 9;
constexpr int kNumDataQualities = 5;
constexpr int kNumCapacities = 4;
constexpr int kNumRules = 6;
constexpr int kNumPolicies = 9;
constexpr int kTotalScenarios = 97200;
constexpr int kTotalTicks = 630;

struct ScenarioCoord {
    int scenario_id;
    int disturbance;
    int claim_regime;
    int data_quality;
    int capacity;
    int rule;
    int policy;
};

struct TraceRecord {
    int scenario_id;
    int tick;
    int season;
    int64_t registered_area;
    int64_t disputed_open_area;
    int64_t opened_cases;
    int64_t pending_cases;
    int64_t court_cases;
    int64_t final_budget;
    double overlap_ratio;
    double boundary_error;
};

struct ScenarioResult {
    ScenarioCoord coord;
    double overlap_area_ratio;
    double dispute_open_peak_unit;
    double resolution_time_tick;
    double court_case_unit;
    double mediation_success_ratio;
    double boundary_error_ratio;
    double survey_cost_unit;
    double smallholder_filing_ratio;
    double budget_deficit_unit;
    double duplicate_title_unit;
    double owner_loss_unit;
    double backlog_clear_tick;
    double registered_area_total;
    double opened_cases_total;
    double fee_income_total;

    double open_terrain_error_ratio;
    double forest_coastal_error_ratio;

    int64_t area_ledger_residual;
    int64_t case_ledger_residual;
    int64_t budget_ledger_residual;

    uint64_t expected_pairs;
    uint64_t observed_pairs;
    uint64_t missing_pairs;
    uint64_t self_pairs;
    double mean_pair_score;
    double std_pair_score;

    std::vector<TraceRecord> trace;
};

struct SimBuffers {
    PairWorkerBuffer pair_buf;
    std::vector<ParcelRecord> parcels;
    std::vector<CaseRecord> cases;
    std::vector<int> active_case_indices;
    std::vector<TraceRecord> trace_buf;

    void init();
};

ScenarioCoord decode_scenario(int scenario_id);
uint64_t scenario_crn_seed(const ScenarioCoord& sc);

ScenarioResult simulate_scenario(
    const CadastralRegistry& reg,
    const EntitySoA& soa,
    SimBuffers& bufs,
    int scenario_id,
    bool collect_trace,
    bool placebo_zero_label = false,
    bool pol2_pol6_interaction = false,
    int single_eco_filter = -1);

}  // namespace catasto
