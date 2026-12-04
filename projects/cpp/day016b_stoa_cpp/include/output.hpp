#pragma once

#include "audit.hpp"
#include "registry.hpp"
#include "report_svg.hpp"
#include "scenarios.hpp"
#include "stages.hpp"
#include "stats.hpp"
#include "types.hpp"
#include <string>
#include <vector>

namespace stoa {

uint64_t write_scenarios_csv(const std::string& path, const std::vector<ScenarioMetrics>& rows);
void write_samples(const std::string& samples_dir, const std::vector<ScenarioMetrics>& rows);
void write_reference_and_sentinel_trace(
    const std::string& trace_path,
    const Registry& reg,
    const PairNetwork& net,
    const std::vector<ScenarioParams>& grid);

int run_small_mode(const std::string& out_dir, int32_t workers, uint64_t* out_hash = nullptr);
int run_full_mode(const std::string& out_dir, const std::string& small_out_dir, int32_t workers);
int run_bench_mode(const std::string& out_dir, int32_t workers);
int run_workers_parity(int32_t workers);
int run_finalize(const std::string& out_dir, const std::string& small_out_dir);

} // namespace stoa
