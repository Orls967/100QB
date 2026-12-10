#pragma once
#include "eval.hpp"
#include "grid.hpp"
#include <string>

namespace symposion {

std::string sha256_file(const std::string& path);
bool write_gzip_file(const std::string& path, const std::string& content);
void count_logic_lines(int& total, int& catalog, int& non_catalog);
long long get_peak_rss_bytes();

bool write_outputs(
    const std::string& out_dir,
    const GridOutput& g,
    const EvalBundle& b,
    const std::string& spec_sha256,
    double elapsed_sec
);

} // namespace symposion
