#pragma once

#include "audit.hpp"
#include "model.hpp"
#include "report_svg.hpp"
#include "stages.hpp"
#include "stats.hpp"
#include <string>
#include <vector>

namespace annona::output {

const char* csv_header() noexcept;
std::string format_scenario_row(const model::ScenarioResult& r);
std::string write_scenarios_csv(const std::string& path, const std::vector<model::ScenarioResult>& results);
void write_samples(const std::string& samples_dir, const std::vector<model::ScenarioResult>& results);
void write_traces(const std::string& path, const std::vector<model::TraceRecord>& records);
void write_stages(const std::string& stages_dir, const std::vector<stages::StageEntry>& list);
int write_manifest(const std::string& out_dir, int sc_count, int svg_count, int stage_count, int trace_count, int sample_count);
std::vector<model::ScenarioResult> load_scenarios_csv(const std::string& path, std::string& csv_hash_out);
void write_results_json(
    const std::string& path,
    const std::string& spec_lock_hash,
    const std::string& csv_hash,
    const std::string& svg_hash,
    const std::string& worker_parity_hash,
    const std::string& run1_hash,
    const std::string& run2_hash,
    const std::string& small_hash,
    double sim_seconds,
    double total_seconds,
    const audit::LineCounts& lc,
    const report_svg::SVGSummary& svg_sum,
    int manifest_entries,
    int trace_records,
    int const_cols,
    bool hole_ok,
    bool sens_ok,
    const std::vector<std::string>& vac_flags,
    const std::vector<stats::HypothesisEval>& hyps,
    const stats::InteractionEval& inter,
    const stats::PlaceboEval& placebo,
    const std::vector<stats::CriterionResult>& criteria,
    const std::array<stats::PolicyCRNEntry, scenarios::kNumPolicies>& policy_crn
);

} // namespace annona::output
