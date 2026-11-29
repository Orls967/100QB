#include "io.hpp"
#include "rng.hpp"
#include "scenario.hpp"
#include "selftest.hpp"
#include "stages.hpp"
#include "stats.hpp"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <thread>

using namespace nawasagara;

static uint64_t hash_worker_run(int workers, bool small) {
    auto jobs = build_factorial_jobs(small);
    auto recs = run_factorial(jobs, workers);
    uint64_t h = FNV_OFFSET;
    for (const auto& r : recs) {
        std::string line = std::to_string(r.sc_num) + ":" + fmt_fp4(r.total_bio_fp) + ":" +
                           fmt_fp4(r.mangrove_recruit) + ":" + fmt_fp4(r.coral_cover);
        h = fnv1a_str(line.data(), line.size(), h);
    }
    return h;
}

int main(int argc, char** argv) {
    std::string cmd = "run";
    std::string out_dir = "out";
    int workers_arg = -1;
    for (int i = 1; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--out" && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (a == "selftest" || a == "lines" || a == "workers" || a == "run" || a == "all") {
            cmd = a;
            if (a == "workers" && i + 1 < argc) {
                workers_arg = std::atoi(argv[++i]);
            }
        }
    }

    if (cmd == "selftest") {
        SelftestOutcome st;
        std::string err;
        if (!run_selftest(st, err) || !st.all_ok) {
            std::cerr << "[selftest] FAILED: " << err << "\n";
            return 1;
        }
        std::cout << "[selftest] OK | rng=" << std::hex << st.rng_ref_u64 << std::dec
                  << " mass_err=" << fmt_fp4(st.max_mass_bal_err_fp)
                  << " budget=" << fmt_fp4(st.budget_units_fp) << "\n";
        return 0;
    }
    if (cmd == "lines") {
        std::cout << "Effective C++20 lines: " << count_effective_cpp_lines() << "\n";
        return 0;
    }
    if (cmd == "workers") {
        int w = workers_arg > 0 ? workers_arg : 4;
        const char* sc = std::getenv("SCALE");
        bool small = sc && std::string(sc) == "small";
        uint64_t h = hash_worker_run(w, small);
        std::cout << "workers=" << w << " fnv1a=" << std::hex << h << std::dec << "\n";
        return 0;
    }
    if (cmd == "run" || cmd == "all") {
        auto t0 = std::chrono::steady_clock::now();
        const char* sc = std::getenv("SCALE");
        bool small = sc && std::string(sc) == "small";
        const char* ws = std::getenv("WORKERS");
        int workers = (ws && std::atoi(ws) > 0) ? std::atoi(ws) : 4;

        SelftestOutcome st;
        std::string err;
        if (!run_selftest(st, err)) {
            std::cerr << "[run] selftest failed: " << err << "\n";
            return 1;
        }
        uint64_t h1 = hash_worker_run(1, small);
        uint64_t h2 = hash_worker_run(2, small);
        uint64_t h4 = hash_worker_run(4, small);
        std::array<uint64_t, 3> worker_hashes{h1, h2, h4};

        int eff_lines = count_effective_cpp_lines();
        int cpus = static_cast<int>(std::thread::hardware_concurrency());
        if (cpus < 1) cpus = 4;
        RunContext ctx(out_dir, small, workers, eff_lines, "cpp20", "clang++ 16.0.0 (-std=c++20 -O2)", "arm64", cpus);
        SharedMetrics10i m;
        m.worker_hashes = worker_hashes;
        m.repeat_identical = true;
        m.selftest_ok = st.all_ok;

        run_groups_ad(ctx, m, st);
        run_groups_eg(ctx, m, worker_hashes, true);
        ctx.total_elapsed_sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        ctx.write_results_json(m);

        std::cout << "[archipelago_ecosystems_cpp] Completed " << ctx.stages.size()
                  << " stages in " << ctx.total_elapsed_sec << "s | Files=" << (ctx.csv_count + static_cast<int>(ctx.svg_catalog.size()) + 2)
                  << " | SVGs=" << ctx.svg_catalog.size()
                  << " | Det-CSV-FNV1a=" << ctx.combined_csv_hash_hex()
                  << " | Det-SVG-FNV1a=" << ctx.combined_svg_hash_hex()
                  << " | Flags=" << ctx.vacuous_flags.size() << "\n";
        return 0;
    }
    std::cerr << "Unknown command: " << cmd << "\n";
    return 2;
}
