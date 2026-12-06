#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "audit.hpp"
#include "model.hpp"
#include "scenarios.hpp"
#include "stats.hpp"

namespace zunft {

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

void write_results_json(
    const std::string& path,
    const RegistryAudit& reg_audit,
    bool trace_ok,
    const AllStatsReport& stats,
    const std::string& hash_hex,
    const std::string& small_hash_hex,
    const std::string& svg_hash_hex,
    std::size_t scenario_count,
    std::size_t svg_count,
    std::size_t manifest_entries,
    std::size_t logical_lines,
    std::size_t total_lines,
    const std::string& spec_sha256,
    double elapsed_ms,
    std::size_t workers);

} // namespace zunft
