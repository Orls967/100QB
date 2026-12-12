#pragma once

#include "eval.hpp"
#include "grid.hpp"

#include <cstdint>
#include <string>

namespace bojagi {

struct ArchiveSizes {
    uint64_t svi_atlas_bytes{0};
    uint64_t svi_sample_bytes{0};
    uint64_t ssvi_bytes{0};
    uint64_t calib_bytes{0};
    uint64_t convergence_bytes{0};

    uint64_t max_bytes() const noexcept;
    bool all_positive() const noexcept;
};

struct LogicLineCounts {
    int total_lines{0};
    int logic_lines_total{0};
    int logic_lines_catalog{0};
    int logic_lines_non_catalog{0};
};

// Pure C++ SHA-256 hex digest of a file.
std::string sha256_file_hex(const std::string& path);

// Extract grid_checksum_fnv1a from a previous results.json file (for --compare-with).
std::string read_checksum_from_results_json(const std::string& path);

// Count production C++20 logic lines in include/ and src/ (excluding tests/).
LogicLineCounts count_production_lines(const std::string& project_root);

// Count project source/config files excluding build/ and out/.
int count_project_files(const std::string& project_root);

// Count int main( definitions inside tests/*.cpp.
int count_test_functions(const std::string& project_root);

// Write all 5 deterministic gzip archives (gzip -n -9, mtime = 0) into out_dir.
ArchiveSizes write_all_archives_gz(const std::string& out_dir, const FullRunBundle& bundle);

// Write complete QNT-17 results.json strictly from computed results.
bool write_results_json(
    const std::string& out_dir,
    const std::string& project_root,
    uint64_t seed,
    int workers,
    const FullRunBundle& bundle,
    const EvalBundle& ev,
    const RunAudit& audit,
    const ArchiveSizes& arch,
    double total_elapsed_sec,
    double peak_rss_mb);

}  // namespace bojagi
