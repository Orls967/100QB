#include "cells.hpp"
#include "eval.hpp"
#include "grid.hpp"
#include "ioout.hpp"
#include "rng.hpp"

#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/resource.h>
#include <vector>

using namespace utsuroi;

static uint64_t get_peak_rss_bytes() {
    struct rusage ru {};
    if (getrusage(RUSAGE_SELF, &ru) == 0) {
#if defined(__APPLE__)
        return static_cast<uint64_t>(ru.ru_maxrss);
#else
        return static_cast<uint64_t>(ru.ru_maxrss) * 1024ULL;
#endif
    }
    return 0ULL;
}

static bool check_has_non_finite(const std::vector<CellStats>& cells) {
    for (const auto& c : cells) {
        if (!std::isfinite(c.mean_lam1) || !std::isfinite(c.mean_overlap1) ||
            !std::isfinite(c.mean_frob_m0) || !std::isfinite(c.mean_rr_m0) ||
            !std::isfinite(c.mean_rr_m2)) {
            return true;
        }
    }
    return false;
}

int main(int argc, char** argv) {
    std::string mode = "small";
    int workers = 8;
    std::string out_dir = "out";
    bool check_parity_flag = false;

    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--mode" && i + 1 < argc) mode = argv[++i];
        else if (a == "--workers" && i + 1 < argc) workers = std::atoi(argv[++i]);
        else if (a == "--out" && i + 1 < argc) out_dir = argv[++i];
        else if (a == "--check-parity") check_parity_flag = true;
    }

    static constexpr uint64_t kFinalSeed = 2026121119ULL;
    static constexpr uint64_t kPilotSeed = 2026121199ULL;
    static constexpr int kFullR[4] = {800, 500, 240, 80};
    static constexpr int kPilotR[4] = {100, 60, 30, 15};

    if (check_parity_flag) {
        std::vector<CellSpec> sspecs = build_small_grid_specs();
        GridRunOutput g1 = run_grid_parallel(sspecs, kFinalSeed, 1, -1);
        GridRunOutput g2 = run_grid_parallel(sspecs, kFinalSeed, 2, -1);
        GridRunOutput g4 = run_grid_parallel(sspecs, kFinalSeed, 4, -1);
        GridRunOutput g8 = run_grid_parallel(sspecs, kFinalSeed, 8, -1);
        bool ok = (g1.grid_checksum_fnv1a == g2.grid_checksum_fnv1a &&
                   g2.grid_checksum_fnv1a == g4.grid_checksum_fnv1a &&
                   g4.grid_checksum_fnv1a == g8.grid_checksum_fnv1a);
        std::cout << "PARITY_CHECK: w1=" << hex_u64(g1.grid_checksum_fnv1a)
                  << " w2=" << hex_u64(g2.grid_checksum_fnv1a)
                  << " w4=" << hex_u64(g4.grid_checksum_fnv1a)
                  << " w8=" << hex_u64(g8.grid_checksum_fnv1a)
                  << " ok=" << (ok ? 1 : 0) << "\n";
        return ok ? 0 : 1;
    }

    if (mode == "pilot") {
        std::vector<CellSpec> pspecs = build_full_grid_specs(kPilotR);
        GridRunOutput g = run_grid_parallel(pspecs, kPilotSeed, workers, -1);
        double est_full_sec = g.elapsed_seconds * 7.2;
        std::cout << "pilot cells=" << g.cells.size() << " sec=" << fmt_fixed(g.elapsed_seconds, 3)
                  << " est_full_8w_sec=" << fmt_fixed(est_full_sec, 2)
                  << " checksum=" << hex_u64(g.grid_checksum_fnv1a) << "\n";
        return 0;
    }

    if (mode == "small") {
        std::vector<CellSpec> sspecs = build_small_grid_specs();
        GridRunOutput g = run_grid_parallel(sspecs, kFinalSeed, workers, -1);
        write_grid_csv_and_gz(out_dir, g.cells);
        std::cout << "small cells=" << g.cells.size() << " workers=" << workers
                  << " checksum=" << hex_u64(g.grid_checksum_fnv1a)
                  << " sec=" << fmt_fixed(g.elapsed_seconds, 3) << "\n";
        return 0;
    }

    if (mode == "full") {
        auto wall0 = std::chrono::steady_clock::now();
        std::filesystem::create_directories(out_dir);

        // Identify heavy cell (c=0.50, N=150, rho=1.40, S1, Gauss) for A11 pooled ESD
        std::vector<CellSpec> fspecs = build_full_grid_specs(kFullR);
        int a11_cid = -1;
        for (const auto& sp : fspecs) {
            if (std::fabs(sp.c - 0.50) < 1e-3 && sp.N == 150 && std::fabs(sp.rho - 1.40) < 1e-6 &&
                sp.structure == StructureKind::S1_HaarSingle && sp.dist == DistKind::Gaussian) {
                a11_cid = sp.cell_id;
                break;
            }
        }

        GridRunOutput g = run_grid_parallel(fspecs, kFinalSeed, workers, a11_cid);
        write_grid_csv_and_gz(out_dir, g.cells);

        std::string hash_hex = hex_u64(g.grid_checksum_fnv1a);
        std::string prev_hash;
        if (std::filesystem::exists(out_dir + "/run1_hash.txt")) {
            std::ifstream ifs(out_dir + "/run1_hash.txt");
            std::getline(ifs, prev_hash);
        }
        bool runs_equal = prev_hash.empty() ? true : (prev_hash == hash_hex);
        if (prev_hash.empty()) {
            std::ofstream r1(out_dir + "/run1_hash.txt", std::ios::trunc);
            r1 << hash_hex << "\n";
        } else {
            std::ofstream r2(out_dir + "/run2_hash.txt", std::ios::trunc);
            r2 << hash_hex << "\n";
        }

        // Real in-run parity check on small grid (worker 1 vs 4)
        std::vector<CellSpec> sspecs = build_small_grid_specs();
        GridRunOutput gw1 = run_grid_parallel(sspecs, kFinalSeed, 1, -1);
        GridRunOutput gw4 = run_grid_parallel(sspecs, kFinalSeed, 4, -1);
        bool parity_1v4 = (gw1.grid_checksum_fnv1a == gw4.grid_checksum_fnv1a);

        std::string spec_sha = sha256_file_hex("SPEC.md");
        bool has_nf = check_has_non_finite(g.cells);
        EvalSummary ev = evaluate_all_results(g.cells, kFinalSeed, ".", parity_1v4, runs_equal, has_nf, spec_sha, 32);

        auto wall1 = std::chrono::steady_clock::now();
        double total_sec = std::chrono::duration<double>(wall1 - wall0).count();
        uint64_t rss = get_peak_rss_bytes();

        write_results_json(out_dir, ".", kFinalSeed, workers, g.elapsed_seconds, total_sec, rss,
                           g.grid_checksum_fnv1a, spec_sha, ev);

        std::cout << "full cells=" << g.cells.size() << " checksum=" << hash_hex
                  << " sim_sec=" << fmt_fixed(g.elapsed_seconds, 3)
                  << " total_sec=" << fmt_fixed(total_sec, 3) << "\n";
        return 0;
    }

    std::cerr << "Unknown mode: " << mode << "\n";
    return 1;
}
