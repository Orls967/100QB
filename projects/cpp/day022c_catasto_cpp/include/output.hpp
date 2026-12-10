#pragma once

#include "audit.hpp"
#include "model.hpp"
#include "report_svg.hpp"
#include "stats.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace catasto {

struct LogicLineCounts {
    int total_lines = 0;
    int logic_lines_total = 0;
    int logic_lines_catalog = 0;
    int logic_lines_non_catalog = 0;
};

struct CriterionEntry {
    std::string id;
    std::string description;
    std::string status;
    std::string measured;
    std::string threshold;
};

std::string sha256_file_hex(const std::string& path);
LogicLineCounts count_production_lines(const std::string& project_root);

uint64_t write_scenarios_csv(const std::string& path, const std::vector<ScenarioResult>& results);
void write_sample_csvs(const std::string& samples_dir, const std::vector<ScenarioResult>& results, int max_samples);
int write_sentinel_traces(const std::string& trace_path, const std::vector<ScenarioResult>& results);
int write_logical_manifest(
    const std::string& manifest_path,
    const std::vector<ScenarioResult>& results,
    int svg_count,
    int trace_count,
    int stage_count,
    int sample_count,
    int eco_count);

CriterionEntry evaluate_criterion(
    const std::string& id,
    const std::string& desc,
    const std::string& measured,
    const std::string& threshold,
    int tier_state,
    bool is_vacuous = false);

void write_results_json(
    const std::string& out_dir,
    const std::string& small_out_dir,
    const std::string& project_root,
    double sim_seconds,
    double total_seconds,
    int workers,
    uint64_t peak_rss_bytes,
    const std::vector<ScenarioResult>& results,
    const SvgBatchStats& svg_stats,
    int stages_completed,
    int trace_records,
    int manifest_entries,
    int distinct_ecosystems,
    int constant_columns,
    const FixtureAuditResult& fixtures,
    const VacuousProbeResult& vac_probes,
    const std::vector<PolicyCRNSummary>& pols,
    const std::vector<HypothesisEval>& hyps,
    const std::vector<std::string>& vacuous_flags,
    const InteractionEval& inter,
    const PlaceboEval& placebo,
    bool hole_ctrl_ok,
    bool sens_pair_ok,
    int loop_allocs,
    bool trace_valid,
    bool archive_verified);

}  // namespace catasto
