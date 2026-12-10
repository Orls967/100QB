#include "eval.hpp"
#include "grid.hpp"
#include "heston.hpp"
#include "io_out.hpp"
#include "qe_mc.hpp"
#include "rng.hpp"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <new>
#include <string>

static std::atomic<bool> g_run_track_alloc{false};
static std::atomic<size_t> g_run_alloc_count{0};

void* operator new(std::size_t sz) {
    if (g_run_track_alloc.load(std::memory_order_relaxed)) {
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
    std::string out_dir = "out";
    int workers = 4;
    bool check_parity = false;
    constexpr uint64_t kSeed = 2026121015ULL;

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--mode" && i + 1 < argc) mode = argv[++i];
        else if (arg == "--out" && i + 1 < argc) out_dir = argv[++i];
        else if (arg == "--workers" && i + 1 < argc) workers = std::stoi(argv[++i]);
        else if (arg == "--check-parity") check_parity = true;
    }

    if (check_parity) {
        uint64_t ref = 0;
        for (int w : {1, 2, 4, 8}) {
            const auto g = symposion::run_grid("small", w, kSeed);
            std::cout << "workers=" << w << " checksum=0x" << std::hex << g.grid_checksum_fnv1a << std::dec << "\n";
            if (ref == 0) ref = g.grid_checksum_fnv1a;
            else if (ref != g.grid_checksum_fnv1a) {
                std::cerr << "PARITY MISMATCH at workers=" << w << "\n";
                return 1;
            }
        }
        std::cout << "PARITY OK: bit-identical across 1/2/4/8 workers\n";
        return 0;
    }

    const auto t0 = std::chrono::steady_clock::now();
    const auto g = symposion::run_grid(mode, workers, kSeed);
    const auto t1 = std::chrono::steady_clock::now();
    const double elapsed = std::chrono::duration<double>(t1 - t0).count();

    // Real runtime verification for K14 (QNT-18): 1 vs 4 worker small-mode parity and hot-loop alloc hook
    const auto g_par1 = symposion::run_grid("small", 1, kSeed);
    const auto g_par4 = symposion::run_grid("small", 4, kSeed);
    const bool parity_verified = (g_par1.grid_checksum_fnv1a != 0 &&
                                  g_par1.grid_checksum_fnv1a == g_par4.grid_checksum_fnv1a);

    const auto sets = symposion::get_parameter_sets(true);
    symposion::Xoshiro256PP rng_alloc(777ULL);
    g_run_alloc_count.store(0, std::memory_order_relaxed);
    g_run_track_alloc.store(true, std::memory_order_relaxed);
    volatile double v_sink = symposion::qe_single_path_var(sets[0], 0.5, 504, rng_alloc);
    g_run_track_alloc.store(false, std::memory_order_relaxed);
    (void)v_sink;
    const bool alloc_verified = (g_run_alloc_count.load(std::memory_order_relaxed) == 0);
    // -O0 vs -O2 comparison requires separate compilation, so cannot be verified inside this binary
    const bool o0_o2_in_run = false;

    const std::string spec_sha = symposion::sha256_file("SPEC.md");
    const auto b = symposion::evaluate_all(g, parity_verified, o0_o2_in_run, alloc_verified);
    if (!symposion::write_outputs(out_dir, g, b, spec_sha, elapsed)) {
        std::cerr << "Failed to write outputs to " << out_dir << "\n";
        return 1;
    }

    std::cout << "Symposion (" << mode << ", workers=" << workers << ") done in " << elapsed
              << "s | checksum=0x" << std::hex << g.grid_checksum_fnv1a << std::dec
              << " | tercapai=" << b.count_tercapai << " sebagian=" << b.count_sebagian
              << " belum=" << b.count_belum << " hampa=" << b.count_hampa << "\n";
    return 0;
}
