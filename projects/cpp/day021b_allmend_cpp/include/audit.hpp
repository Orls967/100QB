#pragma once
#include "model.hpp"
#include "registry.hpp"
#include <string>
#include <vector>

namespace allmend {

struct LineCounts {
    int logical_lines;
    int total_lines;
    int logic_lines_total;
    int logic_lines_catalog;
    int logic_lines_non_catalog;
};

struct AllPairsAuditSummary {
    int64_t expected_pairs;
    int64_t observed_pairs;
    int64_t missing_pairs;
    int64_t self_pairs;
    int pair_failures;
    int ledger_failures;
    int non_finite_count;
    int out_of_bounds_count;
    int constant_columns;
    int loop_allocs;
    bool hole_neg_ctrl_ok;
    bool sensitivity_pair_ok;
};

bool verify_registry(const Registry& reg, int& unused_roles, int& min_role_use);
int check_ecosystem_distinctness(const Registry& reg);
int verify_all_ecosystem_fixtures(const Registry& reg);
bool verify_reference_trace(const std::vector<TraceRecord>& traces);
AllPairsAuditSummary audit_all_scenarios(
    const std::vector<ScenarioResult>& results,
    int loop_allocs,
    bool hole_ok,
    bool sens_ok
);
LineCounts count_cpp_lines(const std::string& root_dir);

} // namespace allmend
