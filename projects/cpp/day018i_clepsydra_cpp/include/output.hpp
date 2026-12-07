#pragma once

#include "model.hpp"

#include <string>
#include <vector>

namespace clepsydra {

extern const char* CSV_HEADER;

void format_scenario_row(const ScenarioRow& r, std::string& buf);
std::string hash_scenarios_csv(const std::vector<ScenarioRow>& rows);
std::string write_scenarios_csv(const std::string& out_dir, const std::vector<ScenarioRow>& rows, bool write_samples);
void write_traces_csv(const std::string& out_dir, const std::vector<TraceEntry>& traces);

} // namespace clepsydra
