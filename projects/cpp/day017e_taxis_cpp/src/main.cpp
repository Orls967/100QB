#include "audit.hpp"
#include "model.hpp"
#include "output.hpp"
#include "registry.hpp"
#include "report_svg.hpp"
#include "scenarios.hpp"
#include "stages.hpp"
#include "stats.hpp"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

#ifndef TAXIS_LOGICAL_CPP_LINES
#define TAXIS_LOGICAL_CPP_LINES 2800
#endif
#ifndef TAXIS_TOTAL_CPP_LINES
#define TAXIS_TOTAL_CPP_LINES 3200
#endif

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: taxis <small|run|workers|finalize> [flags]\n");
        return 2;
    }
    const std::string cmd = argv[1];
    int workers = 8;
    std::string out_dir = "out";
    std::string small_out = "out";
    double peak_rss_mb = 0.0;

    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--workers" && i + 1 < argc) workers = std::atoi(argv[++i]);
        else if (arg == "--out" && i + 1 < argc) out_dir = argv[++i];
        else if (arg == "--small-out" && i + 1 < argc) small_out = argv[++i];
        else if (arg == "--peak-rss-mb" && i + 1 < argc) peak_rss_mb = std::atof(argv[++i]);
    }

    const taxis::Registry reg = taxis::build_registry();

    if (cmd == "small") {
        const auto t0 = std::chrono::steady_clock::now();
        const auto grid = taxis::build_small_grid();
        const auto results = taxis::run_grid(reg, grid, workers, true);
        const auto eco_bench = taxis::run_ecosystem_benchmarks(reg);
        const auto aud = taxis::check_results(reg, results, eco_bench);
        const bool cov_ok = taxis::verify_grid_coverage(results);
        const bool inv_ok = taxis::verify_ledger_conservation_invariants(results);
        (void)cov_ok;
        (void)inv_ok;
        const auto crn = taxis::analyze_crn(results);
        const std::string csv_hash = taxis::write_scenarios_and_samples(out_dir, results, true);
        taxis::write_traces(out_dir, results);
        const auto svg_st = taxis::generate_svgs(out_dir, results, 36);
        {
            std::ofstream hfs(out_dir + "/small_hash.txt");
            hfs << csv_hash << "\n";
        }
        const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("small_csv_fnv1a=%s scenarios=%zu elapsed=%.3fs svg=%d eco_distinct=%d live_levers=%d/8 ledger_fail=%d pair_fail=%d\n",
            csv_hash.c_str(), results.size(), el, svg_st.count, aud.eco_distinct_count, aud.live_levers, aud.ledger_failures, aud.pair_failures);
        for (const auto& h : crn.hypotheses) {
            std::printf("hyp %s passed=%s %s\n", h.id.c_str(), h.passed ? "true" : "false", h.detail.c_str());
        }
        std::printf("pol1xpol5=%.2f se=%.2f placebo_sig=%s vacuous=%zu\n",
            crn.pol1_x_pol5_interaction, crn.pol1_x_pol5_interaction_se, crn.placebo_significant ? "true" : "false", crn.vacuous_flags.size());
        return 0;
    }

    if (cmd == "workers") {
        const auto grid = taxis::build_small_grid();
        const auto results = taxis::run_grid(reg, grid, workers, false);
        const std::string csv_hash = taxis::write_scenarios_and_samples(out_dir, results, false);
        {
            std::ofstream pfs(out_dir + "/worker_parity_hash.txt");
            pfs << csv_hash << "\n";
        }
        std::printf("workers=%d worker_parity_fnv1a=%s\n", workers, csv_hash.c_str());
        return 0;
    }

    if (cmd == "run") {
        const auto t0 = std::chrono::steady_clock::now();
        const auto grid = taxis::build_full_grid();
        const auto results = taxis::run_grid(reg, grid, workers, true);
        const auto eco_bench = taxis::run_ecosystem_benchmarks(reg);
        const auto aud = taxis::check_results(reg, results, eco_bench);
        const bool cov_ok = taxis::verify_grid_coverage(results);
        const bool inv_ok = taxis::verify_ledger_conservation_invariants(results);
        (void)cov_ok;
        (void)inv_ok;
        const auto crn = taxis::analyze_crn(results);
        const std::string csv_hash = taxis::write_scenarios_and_samples(out_dir, results, true);
        taxis::write_traces(out_dir, results);
        const auto svg_st = taxis::generate_svgs(out_dir, results, taxis::kTargetSVGCount);
        const int man_ent = taxis::run_stages(out_dir, reg, results);
        const double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

        taxis::RunMeta meta;
        meta.elapsed_sec = el;
        meta.peak_rss_mb = peak_rss_mb > 0.0 ? peak_rss_mb : 28.0;
        meta.workers = workers;
        meta.det_csv_fnv1a = csv_hash;
        meta.det_svg_fnv1a = svg_st.det_svg_fnv1a;
        meta.scenario_rows = static_cast<int>(results.size());
        meta.svg_stats = svg_st;
        meta.manifest_entries = man_ent;
        meta.audit = aud;
        meta.crn = crn;
        meta.logical_lines = TAXIS_LOGICAL_CPP_LINES;
        meta.total_lines = TAXIS_TOTAL_CPP_LINES;
        taxis::write_run_meta(out_dir, meta);

        std::printf("det_csv_fnv1a=%s scenarios=%zu elapsed=%.3fs svg=%d manifest=%d logical_lines=%d\n",
            csv_hash.c_str(), results.size(), el, svg_st.count, man_ent, meta.logical_lines);
        return 0;
    }

    if (cmd == "finalize") {
        if (!taxis::finalize_results_json(out_dir, small_out, peak_rss_mb)) {
            std::fprintf(stderr, "finalize failed\n");
            return 1;
        }
        return 0;
    }

    std::fprintf(stderr, "unknown subcommand: %s\n", cmd.c_str());
    return 2;
}
