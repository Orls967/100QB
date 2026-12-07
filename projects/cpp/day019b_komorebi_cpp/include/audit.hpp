#pragma once

#include "model.hpp"
#include "registry.hpp"
#include <string>
#include <vector>

namespace komorebi {

struct AuditSummary {
    bool hand_fixtures_ok = false;
    size_t constant_columns = 0;
    size_t non_finite_count = 0;
    int64_t max_ledger_residual = 0;
    size_t ref_trace_rows = 0;
    size_t sentinel_trace_rows = 0;
};

bool VerifyHandFixtures();
void AuditScenarioResults(const std::vector<ScenarioResult>& results, size_t& constant_cols, size_t& non_finite, int64_t& max_res);
bool VerifyRouteCoverage(const std::vector<ScenarioResult>& results, std::array<uint64_t, 6>& totals_out);
size_t ValidateScenarioBounds(const std::vector<ScenarioResult>& results);
bool WriteTraces(const std::string& out_dir, const Registry& reg, const std::vector<ScenarioResult>& sentinel_results, size_t& ref_rows, size_t& sent_rows);

}  // namespace komorebi
