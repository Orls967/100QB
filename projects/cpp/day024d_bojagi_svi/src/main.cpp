#include "alloc_probe.hpp"
#include "atlas.hpp"
#include "eval.hpp"
#include "grid.hpp"
#include "ioout.hpp"
#include "rng.hpp"
#include "treehash.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <sys/resource.h>

using namespace bojagi;

namespace {

double get_peak_rss_mb() noexcept {
    struct rusage ru {};
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
#if defined(__APPLE__)
        return static_cast<double>(ru.ru_maxrss) / (1024.0 * 1024.0);
#else
        return static_cast<double>(ru.ru_maxrss) / 1024.0;
#endif
    }
    return 0.0;
}

std::string find_project_dir() {
    const char* cands[3] = {".", "projects/cpp/day024d_bojagi_svi", "../.."};
    for (const char* c : cands) {
        if (std::filesystem::exists(std::filesystem::path(c) / "SPEC.md")) {
            return std::string(c);
        }
    }
    return ".";
}

// Verify -O0 vs -O2 on mini grid if sibling binary bojagi_o0 exists (built by `make verify`).
void check_o0_vs_o2_sibling(const char* argv0, uint64_t o2_mini_hash, RunAudit& audit) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path exe_dir = fs::path(argv0).parent_path();
    const fs::path o0_bin = exe_dir.empty() ? fs::path("build/bojagi_o0") : (exe_dir / "bojagi_o0");
    if (!fs::exists(o0_bin, ec)) {
        audit.o0_o2_checked = false;
        audit.o0_o2_match = false;
        return;
    }
    const std::string tmp_dir = "/tmp/bojagi_o0_inrun_chk";
    fs::remove_all(tmp_dir, ec);
    const std::string cmd = "\"" + o0_bin.string() + "\" --mode small --workers 4 --out \"" + tmp_dir + "\" > /dev/null 2>&1";
    const int rc = std::system(cmd.c_str());
    if (rc != 0) {
        audit.o0_o2_checked = true;
        audit.o0_o2_match = false;
        fs::remove_all(tmp_dir, ec);
        return;
    }
    const std::string o0_hash = read_checksum_from_results_json(tmp_dir + "/results.json");
    fs::remove_all(tmp_dir, ec);
    const std::string o2_hash = hex_u64(o2_mini_hash);
    audit.o0_o2_checked = true;
    audit.o0_o2_hash = o0_hash;
    audit.o0_o2_match = (!o0_hash.empty() && o0_hash == o2_hash);
}

}  // namespace

int main(int argc, char** argv) {
    std::string mode = "full";
    int workers = 4;
    std::string out_dir = "out";
    bool check_parity_flag = false;
    std::string compare_with_path;
    std::string dump_series_path;
    int64_t dump_cells_sid = -1;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--mode" && i + 1 < argc) {
            mode = argv[++i];
        } else if (arg == "--workers" && i + 1 < argc) {
            workers = std::atoi(argv[++i]);
        } else if (arg == "--out" && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (arg == "--check-parity") {
            check_parity_flag = true;
        } else if (arg == "--compare-with" && i + 1 < argc) {
            compare_with_path = argv[++i];
        } else if (arg == "--dump-series" && i + 1 < argc) {
            dump_series_path = argv[++i];
        } else if (arg == "--dump-cells" && i + 1 < argc) {
            dump_cells_sid = std::atoll(argv[++i]);
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            return 2;
        }
    }

    if (workers < 1) workers = 1;

    if (dump_cells_sid >= 0) {
        dump_single_series_cells(dump_cells_sid);
        return 0;
    }

    if (check_parity_flag) {
        uint64_t h = 0;
        const bool ok = check_worker_parity_1248(kBojagiSeed, h);
        std::cout << "PARITY_CHECK (workers 1/2/4/8): hash=" << hex_u64(h)
                  << " ok=" << (ok ? 1 : 0) << "\n";
        return ok ? 0 : 1;
    }

    if (mode != "full" && mode != "small") {
        std::cerr << "Invalid --mode: " << mode << " (expected small or full)\n";
        return 2;
    }

    const bool full_mode = (mode == "full");
    const auto t_wall0 = std::chrono::steady_clock::now();

    const std::string proj_dir = find_project_dir();
    const std::string spec_sha = sha256_file_hex(proj_dir + "/SPEC.md");
    if (spec_sha.size() != 64) {
        std::cerr << "Failed to hash SPEC.md in " << proj_dir << "\n";
        return 1;
    }

    // Execute real in-run audits (QNT-18: zero boolean literals).
    RunAudit audit{};
    audit.full_mode = full_mode;
    audit.spec_sha256 = spec_sha;
    audit.vacuous_probes_passed = run_vacuous_detector_probes();
    audit.alloc_probe_active = alloc_probe_supported();
    audit.loop_allocs = measure_layer_a_loop_allocs();
    audit.tracked_files_count = count_project_files(proj_dir);
    audit.tests_count = count_test_functions(proj_dir);

    uint64_t parity_hash_u64 = 0ULL;
    if (full_mode) {
        audit.parity_match = check_worker_parity_1248(kBojagiSeed, parity_hash_u64);
        audit.parity_hash = hex_u64(parity_hash_u64);
        check_o0_vs_o2_sibling(argv[0], parity_hash_u64, audit);
    } else {
        // Avoid recursive invocation of bojagi_o0 during small mode; still run real 1/2/4/8 parity if not inside o0 probe.
        const std::string exe_name = std::filesystem::path(argv[0]).filename().string();
        if (exe_name != "bojagi_o0") {
            audit.parity_match = check_worker_parity_1248(kBojagiSeed, parity_hash_u64);
            audit.parity_hash = hex_u64(parity_hash_u64);
        } else {
            parity_hash_u64 = 0ULL;
            audit.parity_match = false;
            audit.parity_hash = "";
        }
    }

    // Core computation (Layers A, B, C).
    const FullRunBundle bundle = run_bojagi_bundle(full_mode, kBojagiSeed, workers, nullptr, dump_series_path);
    const std::string cur_checksum = hex_u64(bundle.grid_checksum);
    audit.run2_checksum = cur_checksum;
    if (!compare_with_path.empty()) {
        audit.compare_provided = true;
        audit.run1_checksum = read_checksum_from_results_json(compare_with_path);
        audit.compare_match = (!audit.run1_checksum.empty() && audit.run1_checksum == cur_checksum);
    }

    // Write deterministic gzip archives BEFORE final criterion evaluation so K01 checks real archive sizes.
    const ArchiveSizes arch = write_all_archives_gz(out_dir, bundle);
    audit.archives_ok = arch.all_positive();
    audit.max_archive_bytes = arch.max_bytes();

    audit.elapsed_sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t_wall0).count();
    audit.peak_rss_mb = get_peak_rss_mb();

    // Evaluate A1..A10, H1..H10, K01..K14.
    const EvalBundle ev = build_evaluation(bundle, kBojagiSeed, workers, audit);

    // Refresh final wall time & RSS after anchor evaluation.
    const double total_elapsed = std::chrono::duration<double>(std::chrono::steady_clock::now() - t_wall0).count();
    const double final_rss_mb = get_peak_rss_mb();

    if (!write_results_json(out_dir, proj_dir, kBojagiSeed, workers, bundle, ev, audit, arch, total_elapsed, final_rss_mb)) {
        std::cerr << "Failed to write " << out_dir << "/results.json\n";
        return 1;
    }

    int ter = 0, seb = 0, bel = 0, ham = 0;
    for (const auto& c : ev.criteria) {
        if (c.status == "tercapai") ++ter;
        else if (c.status == "sebagian") ++seb;
        else if (c.status == "belum tercapai") ++bel;
        else if (c.status == "hampa") ++ham;
    }
    std::printf(
        "day024d (%s, w=%d): %d/%zu tercapai (seb=%d, bel=%d, ham=%d) | checksum=%s | A=%.2fs B=%.2fs C_cal=%.2fs C_mc=%.2fs anch=%.2fs tot=%.2fs | rss=%.2fMB | allocs=%llu\n",
        mode.c_str(), workers, ter, ev.criteria.size(), seb, bel, ham,
        cur_checksum.c_str(),
        bundle.layer_a.elapsed_sec, bundle.layer_b.elapsed_sec,
        bundle.calib.elapsed_sec, bundle.mc.elapsed_sec, ev.anchors_elapsed_sec,
        total_elapsed, final_rss_mb, static_cast<unsigned long long>(audit.loop_allocs));
    return 0;
}
