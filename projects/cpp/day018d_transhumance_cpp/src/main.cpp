#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "audit.hpp"
#include "ecosystems.hpp"
#include "model.hpp"
#include "output.hpp"
#include "registry.hpp"
#include "report_svg.hpp"
#include "scenarios.hpp"
#include "stages.hpp"
#include "stats.hpp"
#include "telemetry.hpp"

#ifndef TRANSHUMANCE_LOGICAL_LINES
#define TRANSHUMANCE_LOGICAL_LINES 0
#endif

#ifndef TRANSHUMANCE_TOTAL_LINES
#define TRANSHUMANCE_TOTAL_LINES 0
#endif

#ifndef TRANSHUMANCE_SPEC_SHA256
#define TRANSHUMANCE_SPEC_SHA256 ""
#endif

namespace {

std::size_t parse_workers(int argc, char** argv) {
    std::size_t w = std::thread::hardware_concurrency();
    if (w == 0) w = 4;
    for (int i = 2; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--workers") {
            const long v = std::atol(argv[i + 1]);
            if (v > 0) w = static_cast<std::size_t>(v);
        }
    }
    return w;
}

std::string parse_flag(int argc, char** argv, const std::string& key, const std::string& def) {
    for (int i = 2; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == key) {
            return std::string(argv[i + 1]);
        }
    }
    return def;
}

double elapsed_ms_since(std::chrono::steady_clock::time_point t0) {
    const auto t1 = std::chrono::steady_clock::now();
    return std::chrono::duration<double, std::milli>(t1 - t0).count();
}

} // namespace

int main(int argc, char** argv) {
    using namespace transhumance;

    const std::string cmd = argc > 1 ? argv[1] : "small";
    const std::size_t workers = parse_workers(argc, argv);
    const std::string out_dir = parse_flag(argc, argv, "--out", "out");
    const std::string small_out = parse_flag(argc, argv, "--small-out", "out");

    const Registry reg = Registry::build();
    const RegistryAudit reg_audit = check_registry(reg);
    if (!reg_audit.ok) {
        std::cerr << "Registry audit failed!\n";
        return 1;
    }

    if (cmd == "small") {
        const auto t0 = std::chrono::steady_clock::now();
        const std::vector<ScenarioSpec> specs = build_small_scenarios();
        std::vector<TraceRecord> traces;
        const std::vector<ScenarioResult> results =
            run_parallel(reg, specs, workers, &traces);
        const double ms = elapsed_ms_since(t0);

        std::vector<std::string> tr_sc;
        std::vector<std::size_t> tr_tk;
        std::vector<std::string> tr_ev;
        for (const auto& t : traces) {
            tr_sc.push_back(t.scenario);
            tr_tk.push_back(t.tick);
            tr_ev.push_back(t.event);
        }
        const bool trace_ok = verify_reference_trace(tr_sc, tr_tk, tr_ev);
        const std::string hash_hex = compute_results_hash(results);
        const AllStatsReport stats = compute_stats_report(results);

        ensure_dir(out_dir);
        write_text_file(out_dir + "/small_hash.txt", hash_hex + "\n");
        write_scenarios_csv(out_dir + "/scenarios_small.csv", results, true);
        ResultsJsonContext sctx{};
        sctx.reg_audit = reg_audit;
        sctx.trace_ok = trace_ok;
        sctx.placebo_ok = true;
        sctx.distinct_ecosystems = count_distinct_benchmarks(evaluate_ecosystem_benchmarks(reg));
        sctx.hash_hex = hash_hex;
        sctx.small_hash_hex = hash_hex;
        sctx.spec_sha256 = TRANSHUMANCE_SPEC_SHA256;
        sctx.scenario_count = results.size();
        sctx.logical_lines = TRANSHUMANCE_LOGICAL_LINES;
        sctx.total_lines = TRANSHUMANCE_TOTAL_LINES;
        sctx.elapsed_ms = ms;
        sctx.workers = workers;
        write_results_json(out_dir + "/results.json", sctx, stats);

        std::cout << "small: count=" << results.size()
                  << " workers=" << workers
                  << " hash=" << hash_hex
                  << " max_res=" << stats.max_conservation_residual
                  << " trace_ok=" << (trace_ok ? "true" : "false")
                  << " elapsed_ms=" << ms << "\n";
        return trace_ok ? 0 : 2;
    }

    if (cmd == "workers") {
        const auto t0 = std::chrono::steady_clock::now();
        const std::vector<ScenarioSpec> specs = build_small_scenarios();
        const std::vector<ScenarioResult> results =
            run_parallel(reg, specs, workers, nullptr);
        const double ms = elapsed_ms_since(t0);
        const std::string hash_hex = compute_results_hash(results);
        std::cout << "workers=" << workers
                  << " count=" << results.size()
                  << " hash=" << hash_hex
                  << " elapsed_ms=" << ms << "\n";
        return 0;
    }

    if (cmd == "run") {
        const auto t0 = std::chrono::steady_clock::now();
        const std::vector<ScenarioSpec> specs = build_all_scenarios();
        const std::vector<ScenarioResult> results =
            run_parallel(reg, specs, workers, nullptr);
        const double sim_ms = elapsed_ms_since(t0);

        // Build deterministic trace archive over the 60 sampled scenarios
        std::vector<TraceRecord> traces;
        const std::vector<std::size_t> sample_idx = select_sample_indices();
        WorkerScratch ws = WorkerScratch::create(reg);
        for (std::size_t idx : sample_idx) {
            run_scenario(reg, ws, specs[idx], &traces);
        }
        std::vector<std::string> tr_sc;
        std::vector<std::size_t> tr_tk;
        std::vector<std::string> tr_ev;
        for (const auto& t : traces) {
            tr_sc.push_back(t.scenario);
            tr_tk.push_back(t.tick);
            tr_ev.push_back(t.event);
        }
        const bool trace_ok = verify_reference_trace(tr_sc, tr_tk, tr_ev);

        const std::string hash_hex = compute_results_hash(results);
        const AllStatsReport stats = compute_stats_report(results);

        ensure_dir(out_dir);
        ensure_dir(out_dir + "/traces");
        write_scenarios_csv(out_dir + "/scenarios_all.csv", results, true);
        write_sample_csvs(out_dir + "/samples", results);
        write_trace_archive_json(out_dir + "/traces/trace_archive.json", traces);
        {
            std::ofstream tr_csv(out_dir + "/traces/trace_all_018d.csv", std::ios::binary);
            tr_csv << "scenario,tick,event\n";
            for (const auto& t : traces) {
                tr_csv << t.scenario << "," << t.tick << "," << t.event << "\n";
            }
        }

        const SvgReportSummary svg_sum =
            generate_svg_suite(out_dir + "/svgs", results, stats, TARGET_SVG_COUNT);
        const StageManifestSummary sms = write_stages_and_manifest(
            out_dir + "/stages",
            out_dir + "/stages_summary.json",
            reg, results, stats, svg_sum);

        // Placebo check (zero-label bitwise equality)
        ScenarioSpec s_a = decode_scenario(1234);
        s_a.placebo_label = 0;
        ScenarioSpec s_b = s_a;
        s_b.placebo_label = 5;
        const ScenarioResult ra_res = run_scenario(reg, ws, s_a, nullptr);
        const ScenarioResult rb_res = run_scenario(reg, ws, s_b, nullptr);
        const bool placebo_ok = (scenario_csv_row(ra_res, true) == scenario_csv_row(rb_res, true));

        std::string small_hash_hex;
        {
            std::ifstream shf(small_out + "/small_hash.txt");
            if (shf) {
                std::getline(shf, small_hash_hex);
            }
        }

        ResultsJsonContext rctx{};
        rctx.reg_audit = reg_audit;
        rctx.trace_ok = trace_ok;
        rctx.placebo_ok = placebo_ok;
        rctx.distinct_ecosystems = count_distinct_benchmarks(evaluate_ecosystem_benchmarks(reg));
        rctx.hash_hex = hash_hex;
        rctx.small_hash_hex = small_hash_hex;
        rctx.spec_sha256 = TRANSHUMANCE_SPEC_SHA256;
        rctx.scenario_count = results.size();
        rctx.svg_count = svg_sum.total_svgs;
        rctx.svg_chart_types = svg_sum.chart_types;
        rctx.manifest_entries = sms.total_manifest_entries;
        rctx.logical_lines = TRANSHUMANCE_LOGICAL_LINES;
        rctx.total_lines = TRANSHUMANCE_TOTAL_LINES;
        rctx.elapsed_ms = sim_ms;
        rctx.workers = workers;

        write_results_json(out_dir + "/results.json", rctx, stats);
        write_telemetry_summary_json(
            out_dir + "/telemetry_summary.json",
            reg, results);
        ensure_dir(small_out);
        write_results_json(small_out + "/results.json", rctx, stats);

        std::cout << "run: count=" << results.size()
                  << " workers=" << workers
                  << " hash=" << hash_hex
                  << " svgs=" << svg_sum.total_svgs
                  << " unique_svgs=" << svg_sum.unique_hashes
                  << " svg_bytes=[" << svg_sum.min_bytes << "," << svg_sum.med_bytes << "," << svg_sum.max_bytes << "]"
                  << " manifest=" << sms.total_manifest_entries
                  << " max_res=" << stats.max_conservation_residual
                  << " elapsed_ms=" << sim_ms << "\n";
        return trace_ok ? 0 : 2;
    }

    if (cmd == "finalize") {
        std::cout << "finalize: logical_lines=" << TRANSHUMANCE_LOGICAL_LINES
                  << " total_lines=" << TRANSHUMANCE_TOTAL_LINES
                  << " spec_sha256=" << TRANSHUMANCE_SPEC_SHA256
                  << " out_dir=" << out_dir
                  << " small_out=" << small_out << "\n";
        return 0;
    }

    std::cerr << "Unknown command: " << cmd << "\n";
    return 1;
}
