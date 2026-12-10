#include "eval.hpp"
#include "grid.hpp"
#include "io_out.hpp"
#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>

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

    const std::string spec_sha = symposion::sha256_file("SPEC.md");
    const auto b = symposion::evaluate_all(g, true, true, true);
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
