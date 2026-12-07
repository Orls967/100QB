#pragma once

#include "audit.hpp"
#include "model.hpp"
#include "registry.hpp"
#include "report_svg.hpp"
#include "stats.hpp"
#include <string>
#include <vector>

namespace komorebi {

inline constexpr size_t kSampleCsvCount = 60;

void CountCppLines(const std::string& project_dir, size_t& total_lines, size_t& catalog_lines, size_t& non_catalog_lines);
std::string ComputeSpecSha256(const std::string& project_dir);
bool WriteScenariosCsvAndSamples(const std::string& out_dir, const std::vector<ScenarioResult>& results, bool write_samples, std::string& hash_out);
bool WriteManifest(const std::string& out_dir, const Registry& reg, const std::vector<ScenarioResult>& results, size_t svg_count, size_t& entries_out, size_t& bytes_out);
bool WriteResultsJson(
    const std::string& out_dir,
    const std::string& project_dir,
    size_t workers,
    uint64_t elapsed_ms,
    const std::string& run1_hash,
    const std::string& run2_hash,
    const std::string& small_hash,
    const std::string& worker_parity_hash,
    const SvgStats& svg_stats,
    size_t manifest_entries,
    size_t manifest_bytes,
    const AuditSummary& audit,
    const std::vector<std::string>& vacuous_flags,
    const std::vector<PolicyCrnSummary>& policy_summary,
    const std::vector<HypothesisReport>& hypotheses,
    double interaction_pol1_pol2,
    bool placebo_identical,
    const std::vector<double>& eco_benchmarks,
    const std::vector<CriterionEval>& criteria,
    bool archive_verified);

}  // namespace komorebi
