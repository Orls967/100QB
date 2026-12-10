#include "analytic.hpp"
#include "discrete.hpp"
#include "eval.hpp"
#include "grid.hpp"
#include "io_out.hpp"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>
#include <string>
#include <vector>

namespace {
std::atomic<bool> g_run_track_allocs{false};
std::atomic<size_t> g_run_alloc_count{0};
}  // namespace

void* operator new(std::size_t sz) {
    if (g_run_track_allocs.load(std::memory_order_relaxed)) {
        g_run_alloc_count.fetch_add(1, std::memory_order_relaxed);
    }
    void* p = std::malloc(sz);
    if (!p) throw std::bad_alloc();
    return p;
}

void operator delete(void* p) noexcept {
    std::free(p);
}

void operator delete(void* p, std::size_t) noexcept {
    std::free(p);
}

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

    // Real runtime checks (QNT-18): 1/2/4/8 small-mode parity, hot-loop allocs, vacuous detector.
    bool parity_verified = true;
    {
        uint64_t ref_ck = 0;
        for (int w : {1, 2, 4, 8}) {
            eunomia::GridConfig pcfg;
            pcfg.small_mode = true;
            pcfg.workers = w;
            const uint64_t ck = eunomia::compute_grid_checksum(eunomia::run_grid(pcfg));
            if (ref_ck == 0) {
                ref_ck = ck;
            } else if (ck != ref_ck) {
                parity_verified = false;
            }
        }
    }

    bool loop_allocs_verified = false;
    {
        eunomia::BarrierParams bp{100.0, 100.0, 0.05, 0.20, 1.0, 90.0, eunomia::ContractType::DOC};
        eunomia::QuadratureWorkspace ws;
        ws.reserve(401);
        const double c_bs = eunomia::bs_call(100.0, 100.0, 0.05, 0.20, 1.0);
        g_run_alloc_count.store(0, std::memory_order_relaxed);
        g_run_track_allocs.store(true, std::memory_order_relaxed);
        const double qv = eunomia::discrete_quadrature(bp, 16, 401, ws);
        const double mcv = eunomia::discrete_mc_single_rep(bp, 16, 256, 98765ULL, 0.85, c_bs);
        g_run_track_allocs.store(false, std::memory_order_relaxed);
        loop_allocs_verified =
            (g_run_alloc_count.load(std::memory_order_relaxed) == 0 && std::isfinite(qv) && std::isfinite(mcv));
    }

    bool vacuous_verified = false;
    {
        std::vector<eunomia::VacuousFlag> tmp_flags;
        const auto s1 =
            eunomia::evaluate_criterion(true, false, true, 1e-13, 1e-12, 5.0, 1.0, "T1", tmp_flags);
        const auto s2 =
            eunomia::evaluate_criterion(true, false, true, 1e-3, 1e-12, 1500.0, 1.0, "T2", tmp_flags);
        const auto s3 =
            eunomia::evaluate_criterion(true, false, true, 1e-3, 1e-12, 5.0, 60.0, "T3", tmp_flags);
        vacuous_verified =
            (s1 == eunomia::Status::Hampa && s2 == eunomia::Status::Hampa &&
             s3 == eunomia::Status::Hampa && tmp_flags.size() == 3);
    }

    const bool schema_verified = !spec_sha.empty();
    const eunomia::EvalBundle eval = eunomia::evaluate_all(
        cells, parity_verified, loop_allocs_verified, vacuous_verified, schema_verified);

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
