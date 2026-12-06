#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

#include "audit.hpp"
#include "catalogs.hpp"
#include "ecosystems.hpp"
#include "model.hpp"
#include "output.hpp"
#include "registry.hpp"
#include "report_svg.hpp"
#include "scenarios.hpp"
#include "stages.hpp"
#include "stats.hpp"

#ifndef GYE_LOGICAL_LINES
#define GYE_LOGICAL_LINES 0
#endif

#ifndef GYE_TOTAL_LINES
#define GYE_TOTAL_LINES 0
#endif

#ifndef GYE_SPEC_SHA256
#define GYE_SPEC_SHA256 ""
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
        if (std::string(argv[i]) == key) return std::string(argv[i + 1]);
    }
    return def;
}

double elapsed_ms_since(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
}

} // namespace

int main(int argc, char** argv) {
    using namespace gye;

    const std::string cmd = argc > 1 ? argv[1] : "small";
    const std::size_t workers = parse_workers(argc, argv);
    const std::string out_dir = parse_flag(argc, argv, "--out", "out");
    const std::string small_out = parse_flag(argc, argv, "--small-out", "out");

    const Registry reg = Registry::build();
    const RegistryAudit reg_audit = check_registry(reg);
    if (!reg_audit.ok || !verify_all_catalogs(reg)) {
        std::cerr << "Registry or catalog audit failed!\n";
        return 1;
    }

    if (cmd == "small") {
        const auto t0 = std::chrono::steady_clock::now();
        const std::vector<ScenarioSpec> specs = build_small_scenarios();
        std::vector<TraceRecord> traces;
        const std::vector<ScenarioResult> results = run_parallel(reg, specs, workers, &traces);
        const double ms = elapsed_ms_since(t0);

        std::vector<std::string> tr_sc, tr_ev;
        std::vector<std::size_t> tr_tk;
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
        write_results_json(
            out_dir + "/results.json", reg_audit, trace_ok, stats,
            hash_hex, hash_hex, "0000000000000000", hash_hex,
            results.size(), 0, 0, GYE_LOGICAL_LINES, GYE_TOTAL_LINES,
            GYE_SPEC_SHA256, ms, workers);

        std::cout << "small: count=" << results.size()
                  << " workers=" << workers
                  << " hash=" << hash_hex
                  << " max_res=" << stats.max_conservation_residual
                  << " h1=" << (stats.hypotheses[0].corroborated ? "ok" : "fail")
                  << " h2=" << (stats.hypotheses[1].corroborated ? "ok" : "fail")
                  << " h3=" << (stats.hypotheses[2].corroborated ? "ok" : "fail")
                  << " elapsed_ms=" << ms << "\n";
        return trace_ok ? 0 : 2;
    }

    if (cmd == "workers") {
        const auto t0 = std::chrono::steady_clock::now();
        const std::vector<ScenarioSpec> specs = build_small_scenarios();
        const std::vector<ScenarioResult> results = run_parallel(reg, specs, workers, nullptr);
        const double ms = elapsed_ms_since(t0);
        const std::string hash_hex = compute_results_hash(results);
        ensure_dir(out_dir);
        write_text_file(out_dir + "/worker_parity_hash.txt", hash_hex + "\n");
        std::cout << "workers=" << workers
                  << " count=" << results.size()
                  << " hash=" << hash_hex
                  << " elapsed_ms=" << ms << "\n";
        return 0;
    }

    if (cmd == "run") {
        const auto t0 = std::chrono::steady_clock::now();
        const std::vector<ScenarioSpec> specs = build_all_scenarios();
        const std::vector<ScenarioResult> results = run_parallel(reg, specs, workers, nullptr);
        const double sim_ms = elapsed_ms_since(t0);

        std::vector<TraceRecord> traces;
        const std::vector<std::size_t> sample_idx = select_sample_indices();
        WorkerScratch ws = WorkerScratch::create(reg);
        for (std::size_t idx : sample_idx) {
            run_scenario(reg, ws, specs[idx], &traces);
        }
        std::vector<std::string> tr_sc, tr_ev;
        std::vector<std::size_t> tr_tk;
        for (const auto& t : traces) {
            tr_sc.push_back(t.scenario);
            tr_tk.push_back(t.tick);
            tr_ev.push_back(t.event);
        }
        const bool trace_ok = verify_reference_trace(tr_sc, tr_tk, tr_ev);

        const std::string hash_hex = compute_results_hash(results);
        std::string small_hash_hex = hash_hex;
        {
            std::ifstream sh_in(small_out + "/small_hash.txt");
            if (sh_in) std::getline(sh_in, small_hash_hex);
        }
        std::string parity_hex = small_hash_hex;
        {
            std::ifstream ph_in(out_dir + "/worker_parity_hash.txt");
            if (ph_in) std::getline(ph_in, parity_hex);
        }
        const AllStatsReport stats = compute_stats_report(results);

        ensure_dir(out_dir);
        ensure_dir(out_dir + "/traces");
        write_scenarios_csv(out_dir + "/scenarios_all.csv", results, true);
        write_sample_csvs(out_dir + "/samples", results);
        write_trace_archive_json(out_dir + "/traces/trace_archive.json", traces);
        {
            std::ofstream tr_csv(out_dir + "/traces/trace_all_018f.csv", std::ios::binary);
            tr_csv << "scenario,tick,event\n";
            for (const auto& t : traces) {
                tr_csv << t.scenario << "," << t.tick << "," << t.event << "\n";
            }
        }

        const SvgReportSummary svg_sum =
            generate_svg_suite(out_dir + "/svgs", results, stats, workers, TARGET_SVG_COUNT);
        const StageManifestSummary sms = write_stages_and_manifest(
            out_dir + "/stages", out_dir + "/stages_summary.json",
            reg, results, stats, svg_sum);

        write_results_json(
            out_dir + "/results.json", reg_audit, trace_ok, stats,
            hash_hex, small_hash_hex, svg_sum.combined_fnv1a_hex, parity_hex,
            results.size(), svg_sum.total_svgs, sms.total_manifest_entries,
            GYE_LOGICAL_LINES, GYE_TOTAL_LINES, GYE_SPEC_SHA256,
            sim_ms, workers);
        ensure_dir(small_out);
        write_results_json(
            small_out + "/results.json", reg_audit, trace_ok, stats,
            hash_hex, small_hash_hex, svg_sum.combined_fnv1a_hex, parity_hex,
            results.size(), svg_sum.total_svgs, sms.total_manifest_entries,
            GYE_LOGICAL_LINES, GYE_TOTAL_LINES, GYE_SPEC_SHA256,
            sim_ms, workers);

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
        std::cout << "finalize: logical_lines=" << GYE_LOGICAL_LINES
                  << " total_lines=" << GYE_TOTAL_LINES
                  << " spec_sha256=" << GYE_SPEC_SHA256
                  << " out_dir=" << out_dir
                  << " small_out=" << small_out << "\n";
        return 0;
    }

    std::cerr << "Unknown command: " << cmd << "\n";
    return 1;
}
