#pragma once
#include "config.hpp"
#include "model.hpp"
#include "scenario.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace fed {

struct StageMeta {
    std::string id;
    std::string name;
    double elapsed_sec = 0.0;
    int files = 0;
};

struct CriterionStatus {
    std::string id;
    std::string status; // tercapai / sebagian / belum tercapai
};

struct SvgCatalogItem {
    std::string rel_path;
    std::string title;
    std::string category;
    size_t bytes = 0;
};

struct SharedMetrics11a {
    std::array<uint64_t, 3> worker_hashes{};
    bool repeat_identical = false;
    bool selftest_ok = false;
    int all_pairs_failures = 0;
    int total_scenarios = 0;
    double crn_median_sec = 0.0;
    std::vector<ScenarioResult> factorial_results;
    std::vector<SentinelDef> sentinels;
    std::vector<CrnRecord> crn_records;
};

class RunContext {
public:
    RunContext(
        std::string out_dir,
        bool small,
        int workers,
        int effective_lines,
        std::string lang,
        std::string toolchain,
        std::string arch,
        int cpus);

    void ensure_dirs();
    void write_csv(const std::string& rel_path, const std::string& content, bool track_det = true);
    void write_svg(const std::string& rel_path, const std::string& title, const std::string& category, const std::string& xml);
    void write_text(const std::string& rel_path, const std::string& content);
    void add_stage(const std::string& id, const std::string& name, double elapsed_sec, int files);
    void write_results_json(const SharedMetrics11a& m);

    std::string combined_csv_hash_hex() const;
    std::string combined_svg_hash_hex() const;
    std::string worker_parity_hex(const std::array<uint64_t, 3>& wh) const;

    std::string out_dir;
    bool small = false;
    int workers = 4;
    int effective_lines = 0;
    std::string lang;
    std::string toolchain;
    std::string arch;
    int cpus = 4;
    double total_elapsed_sec = 0.0;

    int csv_count = 0;
    size_t csv_bytes = 0;
    size_t svg_bytes = 0;
    size_t max_svg_bytes = 0;
    int bad_svg_count = 0;
    int other_files = 0;
    uint64_t csv_hash = 0;
    uint64_t svg_hash = 0;

    std::vector<StageMeta> stages;
    std::vector<SvgCatalogItem> svg_catalog;
    std::vector<std::string> vacuous_flags;
    std::vector<CriterionStatus> criteria;
};

int count_effective_cpp_lines();

} // namespace fed
