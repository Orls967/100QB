#include "output.hpp"
#include "report_svg.hpp"
#include "stages.hpp"
#include "stats.hpp"
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>

#ifndef AGORA_LOGICAL_LINES
#define AGORA_LOGICAL_LINES 0
#endif
#ifndef AGORA_TOTAL_LINES
#define AGORA_TOTAL_LINES 0
#endif
#include <string>
#include <vector>

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: agora <small|run|workers|finalize> [--small] [--hash-only] [--workers N] [--out DIR] [--small-out DIR]\n";
        return 1;
    }

    const std::string subcmd = argv[1];
    bool small_mode = (subcmd == "small" || subcmd == "workers");
    bool hash_only = (subcmd == "workers");
    std::size_t workers = 4;
    std::string out_dir = "out";
    std::string small_out = "out";

    for (int i = 2; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--small") {
            small_mode = true;
        } else if (arg == "--hash-only") {
            hash_only = true;
        } else if (arg == "--workers" && i + 1 < argc) {
            workers = static_cast<std::size_t>(std::max(1, std::atoi(argv[++i])));
        } else if (arg == "--out" && i + 1 < argc) {
            out_dir = argv[++i];
        } else if (arg == "--small-out" && i + 1 < argc) {
            small_out = argv[++i];
        }
    }
    (void)small_out;

    if (subcmd == "finalize") {
        const char* req[5] = {
            "results.json",
            "audit_summary.json",
            "manifest.txt",
            "scenarios_all.csv.gz",
            "svgs_all.tar.gz",
        };
        for (const char* f : req) {
            if (!std::filesystem::is_regular_file(out_dir + "/" + f)) {
                std::cerr << "Missing required artifact: " << out_dir << "/" << f << "\n";
                return 1;
            }
        }
        std::cout << "FINALIZE_OK out=" << out_dir << "\n";
        return 0;
    }

    if (subcmd != "small" && subcmd != "run" && subcmd != "workers") {
        std::cerr << "Unknown subcommand: " << subcmd << "\n";
        return 1;
    }

    const auto t_start = std::chrono::steady_clock::now();
    const agora::SimulationPipelineResult res = agora::ExecuteAgoraPipeline(small_mode, workers);

    const std::size_t constant_cols = agora::CountConstantColumns(res.rows);
    const std::vector<agora::PolicyCrnSummary> policies = agora::ComputePolicyCrn(res.rows);
    std::vector<agora::HypothesisCheck> hypotheses;
    agora::InteractionCheck interaction{};
    std::vector<std::string> vac_flags;
    agora::EvaluateHypotheses(res.rows, hypotheses, interaction, vac_flags);

    int64_t max_slot_res = 0, max_cust_res = 0, max_perm_res = 0;
    for (const auto& r : res.rows) {
        max_slot_res = std::max(max_slot_res, std::abs(r.slot_residual));
        max_cust_res = std::max(max_cust_res, std::abs(r.customer_residual));
        max_perm_res = std::max(max_perm_res, std::abs(r.permit_residual));
    }

    if (hash_only) {
        const std::string det_hash = agora::HashScenariosCsv(res.rows);
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - t_start
        ).count();
        std::cout << "HASH_ONLY mode=" << (small_mode ? "small" : "full")
                  << " workers=" << workers
                  << " scenarios=" << res.rows.size()
                  << " elapsed_ms=" << elapsed
                  << " det_csv_fnv1a=" << det_hash << "\n";
        return 0;
    }

    std::filesystem::create_directories(out_dir);
    const auto [det_hash, sample_count] = agora::WriteScenariosCsvAndSamples(out_dir, res.rows);
    agora::WriteBenchmarkEcosystems(out_dir, res.registry.ecosystems);
    agora::WriteTraceSentinel(out_dir, res.traces);

    const agora::AuditMeta ameta{
        &res.registry,
        res.unused_roles,
        res.min_entities_per_role,
        res.trace_ok,
        res.hand_ok,
        res.catalog_ok,
        res.distinct_ecosystems,
        constant_cols,
        res.placebo_diff,
        max_slot_res,
        max_cust_res,
        max_perm_res,
    };
    agora::WriteAuditSummary(out_dir, ameta);

    const std::size_t target_svgs = small_mode ? agora::kSmallSvgCount : agora::kFullSvgCount;
    const auto [svg_names, det_svg_fnv1a] = agora::GenerateSvgs(
        out_dir, res.rows, policies, res.registry.ecosystems, target_svgs
    );
    const auto [manifest_entries, manifest_bytes] = agora::WriteManifest(
        out_dir, svg_names, sample_count, res.rows, res.traces, res.registry.ecosystems
    );

    if (small_mode) {
        std::ofstream sf(out_dir + "/small_hash.txt");
        sf << det_hash << "\n";
    }
    std::string small_hash = det_hash;
    if (!small_mode) {
        std::ifstream sf(small_out + "/small_hash.txt");
        if (sf) {
            std::getline(sf, small_hash);
        }
    }
    std::size_t non_finite_count = 0;
    for (const auto& r : res.rows) {
        if (!std::isfinite(r.purchasing_customer_unit) ||
            !std::isfinite(r.fee_revenue_unit) ||
            !std::isfinite(r.slot_utilization_ratio)) {
            ++non_finite_count;
        }
    }

    const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - t_start
    ).count();

    agora::ResultsMeta rmeta{};
    rmeta.mode = small_mode ? "small" : "full";
    rmeta.workers = workers;
    rmeta.elapsed_ms = elapsed_ms;
    rmeta.det_csv_fnv1a = det_hash;
    rmeta.det_svg_fnv1a = det_svg_fnv1a;
    rmeta.small_csv_fnv1a = small_hash;
    rmeta.scenarios_run = res.rows.size();
    rmeta.svg_count = svg_names.size();
    rmeta.sample_count = sample_count;
    rmeta.manifest_entries = manifest_entries;
    rmeta.manifest_bytes = manifest_bytes;
    rmeta.logical_lines = AGORA_LOGICAL_LINES;
    rmeta.total_lines = AGORA_TOTAL_LINES;
    rmeta.constant_cols = constant_cols;
    rmeta.non_finite_count = non_finite_count;
    rmeta.audit = &ameta;
    rmeta.vac_flags = vac_flags;
    rmeta.policies = policies;
    rmeta.hypotheses = hypotheses;
    rmeta.interaction = interaction;
    agora::WriteResultsJson(out_dir, rmeta);

    std::cout << "DONE mode=" << rmeta.mode
              << " workers=" << workers
              << " scenarios=" << res.rows.size()
              << " svgs=" << svg_names.size()
              << " manifest_entries=" << manifest_entries
              << " manifest_bytes=" << manifest_bytes
              << " elapsed_ms=" << elapsed_ms
              << " det_csv_fnv1a=" << det_hash
              << " det_svg_fnv1a=" << det_svg_fnv1a << "\n";
    return 0;
}
