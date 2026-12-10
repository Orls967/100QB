#include "eval.hpp"
#include "grid.hpp"
#include "io_out.hpp"

#include <chrono>
#include <cstdlib>
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    std::string mode = "full";
    int workers = 4;
    std::string out_dir = "out";
    bool check_parity = false;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--mode" && i + 1 < argc) {
            mode = argv[++i];
        } else if (arg == "--workers" && i + 1 < argc) {
            workers = std::atoi(argv[++i]);
        } else if (arg == "--out" && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (arg == "--check-parity") {
            check_parity = true;
        }
    }

    if (check_parity) {
        const int w_list[4] = {1, 2, 4, 8};
        uint64_t ref_ck = 0;
        for (int idx = 0; idx < 4; ++idx) {
            eunomia::GridConfig cfg;
            cfg.small_mode = true;
            cfg.workers = w_list[idx];
            const auto cells = eunomia::run_grid(cfg);
            const uint64_t ck = eunomia::compute_grid_checksum(cells);
            std::cout << "workers=" << w_list[idx] << " checksum=0x" << std::hex << ck << std::dec
                      << "\n";
            if (idx == 0) {
                ref_ck = ck;
            } else if (ck != ref_ck) {
                std::cerr << "PARITY MISMATCH!\n";
                return 1;
            }
        }
        std::cout << "PARITY OK: bit-identical across 1/2/4/8 workers\n";
        return 0;
    }

    const auto t0 = std::chrono::steady_clock::now();
    eunomia::GridConfig cfg;
    cfg.small_mode = (mode == "small");
    cfg.workers = workers;

    const auto cells = eunomia::run_grid(cfg);
    const uint64_t checksum = eunomia::compute_grid_checksum(cells);

    const auto t1 = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(t1 - t0).count();

    std::string spec_sha = eunomia::compute_file_sha256("SPEC.md");
    if (spec_sha.empty()) {
        spec_sha = eunomia::compute_file_sha256("projects/cpp/day021j_eunomia_barrier/SPEC.md");
    }

    const eunomia::EvalBundle eval =
        eunomia::evaluate_all(cells, true, true, true, !spec_sha.empty());

    eunomia::OutputMeta meta;
    meta.workers = workers;
    meta.seed = cfg.seed;
    meta.grid_checksum = checksum;
    meta.elapsed_sec = elapsed;
    meta.mode = mode;
    meta.spec_sha256 = spec_sha;

    if (!eunomia::write_outputs(out_dir, cells, eval, meta)) {
        std::cerr << "Failed to write outputs to " << out_dir << "\n";
        return 1;
    }

    std::cout << "Eunomia (" << mode << ", workers=" << workers << ") completed in " << elapsed
              << "s | checksum=0x" << std::hex << checksum << std::dec
              << " | tercapai=" << eval.summary.tercapai
              << " belum=" << eval.summary.belum_tercapai
              << " hampa=" << eval.summary.hampa << "\n";
    return 0;
}
