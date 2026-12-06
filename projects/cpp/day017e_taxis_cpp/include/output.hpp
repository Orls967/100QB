#pragma once

#include "audit.hpp"
#include "model.hpp"
#include "report_svg.hpp"
#include "stats.hpp"

#include <string>
#include <vector>

namespace taxis {

struct RunMeta {
    double elapsed_sec = 0.0;
    double peak_rss_mb = 0.0;
    int workers = 8;
    std::string det_csv_fnv1a;
    std::string det_svg_fnv1a;
    std::string small_csv_fnv1a;
    int scenario_rows = 0;
    SVGStats svg_stats{};
    int manifest_entries = 0;
    AuditSummary audit{};
    CRNReport crn{};
    int logical_lines = 0;
    int total_lines = 0;
};

std::string write_scenarios_and_samples(const std::string& out_dir, const std::vector<ScenarioResult>& results, bool write_samples);
void write_traces(const std::string& out_dir, const std::vector<ScenarioResult>& results);
void write_run_meta(const std::string& out_dir, const RunMeta& meta);
bool finalize_results_json(const std::string& run_dir, const std::string& small_out_dir, double peak_rss_override);

} // namespace taxis
