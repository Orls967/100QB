#pragma once

#include "model.hpp"
#include "registry.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace catasto {

struct FixtureAuditResult {
    bool overlap_fixture_ok;
    bool mediation_fixture_ok;
    bool court_cost_fixture_ok;
    bool boundary_error_fixture_ok;
    bool ledger_fixture_ok;
    int total_passed;
};

struct VacuousProbeResult {
    bool high_t_flagged;
    bool high_d_flagged;
    bool low_se_flagged;
    int probes_passed;
};

FixtureAuditResult run_hand_calculated_fixtures(const CadastralRegistry& reg);
VacuousProbeResult run_vacuous_detector_probes();
int count_distinct_ecosystems(const std::vector<double>& eco_scores);
int count_constant_metric_columns(const std::vector<ScenarioResult>& results);
bool validate_trace_records(const std::vector<ScenarioResult>& results, int& total_trace_records);

}  // namespace catasto
