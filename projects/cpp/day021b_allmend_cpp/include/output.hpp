#pragma once
#include "model.hpp"
#include "stages.hpp"
#include <string>
#include <vector>

namespace allmend {

const char* scenarios_csv_header();
void format_scenario_row(std::string& out, const ScenarioResult& r);
std::string write_scenarios_csv(const std::string& path, const std::vector<ScenarioResult>& results);
std::string hash_scenarios_csv(const std::vector<ScenarioResult>& results);
void write_samples(const std::string& dir, const std::vector<ScenarioResult>& results);
void write_traces(const std::string& path, const std::vector<TraceRecord>& traces);
void write_stages(const std::string& dir, const std::vector<StageArtifact>& stages);
int write_manifest(const std::string& dir, int n_sc, int n_svg, int n_stg, int n_tr, int n_smp);
std::string sha256_file(const std::string& path);

} // namespace allmend
