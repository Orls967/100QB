#pragma once
#include "config.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace nawasagara {

struct StageRecord {
    std::string id;
    std::string name;
    double elapsed_sec;
    int files;
};

struct SVGCatalogEntry {
    std::string fam;
    std::string file;
    std::string title;
    size_t bytes;
    uint64_t hash;
};

struct FileHashEntry {
    std::string rel;
    size_t bytes;
    uint64_t hash;
    std::string kind;
};

struct SharedMetrics10i {
    int range_viol = 0;
    int negative_states = 0;
    int role_violations = 0;
    int64_t max_mass_bal_err_fp = 0;
    int total_scenarios = 0;
    int64_t mean_total_bio_fp = 0;
    int64_t mean_jain_fp = 0;
    int64_t mean_recov_fp = 0;
    std::array<uint64_t, 3> worker_hashes{};
    bool repeat_identical = true;
    int broken_links = 0;
    int bad_xml_count = 0;
    size_t max_svg_bytes = 0;
    int crn_reps = 0;
    int64_t crn_paired_diff_fp = 0;
    int64_t fixture_max_err_fp = 0;
    bool budget_eq = false;
    bool zero_harv_ok = false;
    bool zero_conn_ok = false;
    std::array<bool, N_ECOS> eco_bench_ok{};
    bool selftest_ok = false;
};

class RunContext {
public:
    std::string out_dir;
    bool small;
    int workers;
    int eff_lines;
    std::string lang;
    std::string toolchain_ver;
    std::string arch;
    int cpus;
    double total_elapsed_sec = 0.0;
    std::vector<StageRecord> stages;
    std::vector<FileHashEntry> files;
    std::vector<SVGCatalogEntry> svg_catalog;
    std::vector<std::string> vacuous_flags;
    int csv_count = 0;
    int64_t csv_total_bytes = 0;
    int64_t svg_total_bytes = 0;
    int bad_xml_count = 0;
    size_t max_svg_bytes = 0;

    RunContext(std::string out_d, bool sm, int w, int lines, std::string l, std::string ver, std::string ar, int c);
    std::string out_path(const std::string& rel) const;
    void record_file(const std::string& stage, const std::string& rel, size_t size, uint64_t hash, bool is_csv, const std::string& kind);
    void write_raw_file(const std::string& stage, const std::string& rel, const std::string& content, bool is_csv, const std::string& kind);
    void write_csv(const std::string& stage, const std::string& rel, const std::vector<std::string>& headers, const std::vector<std::vector<std::string>>& rows, const std::string& kind);
    void write_svg(const std::string& fam, const std::string& file, const std::string& title, const std::string& body);
    void record_stage(const std::string& id, const std::string& name, double elapsed_sec, int f_count);
    std::string combined_csv_hash_hex() const;
    std::string combined_svg_hash_hex() const;
    int build_gallery_html();
    void write_results_json(const SharedMetrics10i& m);
};

int count_effective_cpp_lines();

} // namespace nawasagara
