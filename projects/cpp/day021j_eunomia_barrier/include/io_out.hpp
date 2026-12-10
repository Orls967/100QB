#pragma once

#include "eval.hpp"
#include "grid.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace eunomia {

struct OutputMeta {
    int workers = 4;
    uint64_t seed = 2026121009ULL;
    uint64_t grid_checksum = 0;
    double elapsed_sec = 0.0;
    std::string mode = "full";
    std::string spec_sha256;
};

std::string compute_file_sha256(const std::string& path);
bool write_gzip_file(const std::string& path, const std::string& content);
bool write_outputs(const std::string& out_dir,
                   const std::vector<CellResult>& cells,
                   const EvalBundle& eval,
                   const OutputMeta& meta);

}  // namespace eunomia
