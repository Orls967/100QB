#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "audit.hpp"
#include "model.hpp"
#include "scenarios.hpp"
#include "stats.hpp"

namespace transhumance {

std::string compute_results_hash(const std::vector<ScenarioResult>& results);

void ensure_dir(const std::string& path);

void write_scenarios_csv(
    const std::string& path,
    const std::vector<ScenarioResult>& results,
    bool include_scenario_col);

void write_sample_csvs(
    const std::string& samples_dir,
    const std::vector<ScenarioResult>& results);

void write_trace_archive_json(
    const std::string& path,
    const std::vector<TraceRecord>& traces);

void write_text_file(const std::string& path, const std::string& content);

struct CriterionEntry {
    std::string id;
    std::string description;
    std::string status;
    std::string measured;
    std::string threshold;
};

struct ResultsJsonContext {
    RegistryAudit reg_audit;
    bool trace_ok = false;
    bool placebo_ok = false;
    std::size_t distinct_ecosystems = 0;
    std::string hash_hex;
    std::string small_hash_hex;
    std::string spec_sha256;
    std::size_t scenario_count = 0;
    std::size_t svg_count = 0;
    std::size_t svg_chart_types = 6;
    std::size_t manifest_entries = 0;
    std::size_t logical_lines = 0;
    std::size_t total_lines = 0;
    double elapsed_ms = 0.0;
    std::size_t workers = 0;
};

std::vector<CriterionEntry> evaluate_criteria(
    const ResultsJsonContext& ctx,
    const AllStatsReport& stats);

void write_results_json(
    const std::string& path,
    const ResultsJsonContext& ctx,
    const AllStatsReport& stats);

} // namespace transhumance
