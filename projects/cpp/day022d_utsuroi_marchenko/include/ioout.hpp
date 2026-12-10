#pragma once

#include "cells.hpp"
#include "eval.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace utsuroi {

struct LogicLineCounts {
    int total_lines = 0;
    int logic_lines_total = 0;
    int logic_lines_catalog = 0;
    int logic_lines_non_catalog = 0;
};

std::string sha256_file_hex(const std::string& path);
LogicLineCounts count_production_lines(const std::string& project_root);

void write_grid_csv_and_gz(const std::string& out_dir, const std::vector<CellStats>& cells);

void write_results_json(
    const std::string& out_dir,
    const std::string& project_root,
    uint64_t seed,
    int workers,
    double sim_seconds,
    double total_seconds,
    uint64_t peak_rss_bytes,
    uint64_t grid_checksum_fnv1a,
    const std::string& spec_sha256,
    const EvalSummary& ev);

}  // namespace utsuroi
