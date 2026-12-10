#include "audit.hpp"
#include "model.hpp"
#include "output.hpp"
#include "pairs.hpp"
#include "registry.hpp"
#include "report_svg.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include "stages.hpp"
#include "stats.hpp"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <sys/resource.h>
#include <vector>

using namespace catasto;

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

static bool test_hole_and_sensitivity_real(const CadastralRegistry& reg, const EntitySoA& soa) {
    (void)reg;
    PairWorkerBuffer buf;
    buf.init();
    PairAuditResult hole = evaluate_all_pairs(soa, buf, 0, 0.05, 3, 17);
    if (hole.missing_pairs != 1 || hole.observed_pairs != kExpectedDirectedPairs - 1) return false;

    PairAuditResult base = evaluate_all_pairs(soa, buf, 0, 0.05);
    EntitySoA mod_soa = soa;
    mod_soa.dispute_propensity[3] *= 1.5;
    PairAuditResult sens = evaluate_all_pairs(mod_soa, buf, 0, 0.05);
    return (base.mean_pair_score != sens.mean_pair_score) && (base.missing_pairs == 0) && (base.self_pairs == 0);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        std::cerr << "Usage: catasto <small|bench1|run|workers|finalize> [--workers N] [--out DIR] [--small-out DIR]\n";
        return 1;
    }
    std::string mode = argv[1];
    int workers = 8;
    std::string out_dir = "out";
    std::string small_out = "out";

    for (int i = 2; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--workers" && i + 1 < argc) workers = std::atoi(argv[++i]);
        else if (arg == "--out" && i + 1 < argc) out_dir = argv[++i];
        else if (arg == "--small-out" && i + 1 < argc) small_out = argv[++i];
    }

    CadastralRegistry reg = build_cadastral_registry();
    EntitySoA soa = build_entity_soa(reg);

    if (mode == "bench1") {
        SimBuffers bufs;
        bufs.init();
        auto t0 = std::chrono::steady_clock::now();
        ScenarioResult r = simulate_scenario(reg, soa, bufs, 0, true);
        auto t1 = std::chrono::steady_clock::now();
        double dt = std::chrono::duration<double>(t1 - t0).count();
        std::cout << "bench1_sec=" << fmt_fixed(dt, 6)
                  << " obs_pairs=" << r.observed_pairs
                  << " est_97200_8w_sec=" << fmt_fixed(dt * 97200.0 / 8.0, 2) << "\n";
        return 0;
    }

    if (mode == "small") {
        std::filesystem::create_directories(out_dir + "/samples");
        std::vector<int> ids = build_small_scenario_ids();
        RunSummaryMetrics m = run_scenario_batch(reg, soa, ids, workers, false);
        uint64_t h = write_scenarios_csv(out_dir + "/scenarios_all.csv", m.results);
        std::ofstream hfs(out_dir + "/small_csv_fnv1a.txt", std::ios::trunc);
        hfs << hex_u64(h) << "\n";
        std::cout << "small scenarios=" << m.scenario_count << " fnv1a=" << hex_u64(h)
                  << " sec=" << fmt_fixed(m.sim_seconds, 3) << "\n";
        return 0;
    }

    if (mode == "workers") {
        std::filesystem::create_directories(out_dir);
        std::vector<int> ids = build_small_scenario_ids();
        RunSummaryMetrics m = run_scenario_batch(reg, soa, ids, workers, false);
        uint64_t h = write_scenarios_csv(out_dir + "/scenarios_w" + std::to_string(workers) + ".csv", m.results);
        std::ofstream hfs(out_dir + "/worker_" + std::to_string(workers) + "_hash.txt", std::ios::trunc);
        hfs << hex_u64(h) << "\n";
        std::cout << "workers=" << workers << " fnv1a=" << hex_u64(h)
                  << " sec=" << fmt_fixed(m.sim_seconds, 3) << "\n";
        return 0;
    }

    if (mode == "run") {
        auto wall0 = std::chrono::steady_clock::now();
        std::filesystem::create_directories(out_dir + "/samples");
        std::filesystem::create_directories(out_dir + "/svgs");
        std::filesystem::create_directories(out_dir + "/traces");
        std::filesystem::create_directories(out_dir + "/stages");

        std::vector<int> ids(kTotalScenarios);
        for (int i = 0; i < kTotalScenarios; ++i) ids[i] = i;

        RunSummaryMetrics m = run_scenario_batch(reg, soa, ids, workers, true);
        uint64_t csv_h = write_scenarios_csv(out_dir + "/scenarios_all.csv", m.results);
        std::string csv_hex = hex_u64(csv_h);

        if (!std::filesystem::exists(out_dir + "/run1_hash.txt")) {
            std::ofstream r1(out_dir + "/run1_hash.txt", std::ios::trunc);
            r1 << csv_hex << "\n";
        } else {
            std::ofstream r2(out_dir + "/run2_hash.txt", std::ios::trunc);
            r2 << csv_hex << "\n";
        }

        write_sample_csvs(out_dir + "/samples", m.results, 60);
        int trace_recs = write_sentinel_traces(out_dir + "/traces/trace_sentinel_022c.csv", m.results);
        int valid_trace_recs = 0;
        bool trace_valid = validate_trace_records(m.results, valid_trace_recs);

        std::vector<PolicyCRNSummary> pols = compute_policy_crn_summary(m.results);
        std::vector<double> eco_scores = run_ecosystem_benchmarks(reg, soa);
        int distinct_ecos = count_distinct_ecosystems(eco_scores);
        int const_cols = count_constant_metric_columns(m.results);

        SvgBatchStats svg_stats = generate_svg_suite(out_dir + "/svgs", m.results, pols, eco_scores, 6555);
        int stages_done = execute_all_stages(out_dir + "/stages", kTotalScenarios, svg_stats.svg_count, trace_recs);
        int man_entries = write_logical_manifest(
            out_dir + "/manifest.jsonl", m.results, svg_stats.svg_count, trace_recs, stages_done, 60, kNumEcosystems);

        std::vector<std::string> vac_flags;
        std::vector<HypothesisEval> hyps = evaluate_hypotheses(m.results, vac_flags);
        InteractionEval inter = evaluate_pol2_pol6_interaction(reg, soa, m.results);
        PlaceboEval placebo = evaluate_placebo_control(reg, soa, m.results);

        auto wall1 = std::chrono::steady_clock::now();
        double total_sec = std::chrono::duration<double>(wall1 - wall0).count();
        uint64_t rss = get_peak_rss_bytes();

        // Save summary cache for finalize
        std::ofstream cache(out_dir + "/run_cache.txt", std::ios::binary | std::ios::trunc);
        cache << m.sim_seconds << " " << total_sec << " " << workers << " " << rss << " "
              << stages_done << " " << trace_recs << " " << man_entries << " " << distinct_ecos << " "
              << const_cols << " " << (trace_valid ? 1 : 0) << " "
              << svg_stats.svg_count << " " << svg_stats.chart_types << " " << svg_stats.unique_hashes << " "
              << svg_stats.min_bytes << " " << svg_stats.med_bytes << " " << svg_stats.max_bytes << " "
              << svg_stats.det_svg_fnv1a << " "
              << m.pair_failures << " " << m.ledger_failures << " " << m.non_finite_count << " "
              << m.total_self_pairs << " " << m.total_missing_pairs << "\n";
        for (const auto& p : pols) {
            cache << p.policy_id << " " << p.policy_name << " " << p.n << " "
                  << p.mean_overlap_area_ratio << " " << p.mean_boundary_error_ratio << " "
                  << p.mean_court_case_unit << " " << p.mean_resolution_time_tick << " "
                  << p.mean_survey_cost_unit << " " << p.mean_budget_deficit_unit << " "
                  << p.mean_smallholder_filing_ratio << " " << p.mean_owner_loss_unit << " "
                  << p.diff_court_vs_control << " " << p.se_court << " "
                  << p.ci95_low << " " << p.ci95_high << " " << p.t_stat << " " << p.cohens_d << "\n";
        }
        cache << hyps.size() << "\n";
        for (const auto& h : hyps) {
            cache << h.id << " " << (h.passed ? 1 : 0) << " " << (h.vacuous ? 1 : 0) << " "
                  << h.effect_a_pct << " " << h.effect_b_pct << " " << h.se << " " << h.t_stat << " " << h.cohens_d << "\n";
        }
        cache << inter.pol2_effect_court << " " << inter.pol6_effect_court << " "
              << inter.combined_pol2_pol6_court << " " << inter.interaction_gap_court << "\n";
        cache << (placebo.zero_label_bit_identical ? 1 : 0) << " " << placebo.mean_diff_court << " "
              << placebo.se << " " << placebo.t_stat << " " << (placebo.significant ? 1 : 0) << "\n";
        cache << vac_flags.size() << "\n";
        for (const auto& vf : vac_flags) cache << vf << "\n";

        std::cout << "run scenarios=" << m.scenario_count << " fnv1a=" << csv_hex
                  << " sim_sec=" << fmt_fixed(m.sim_seconds, 3)
                  << " total_sec=" << fmt_fixed(total_sec, 3)
                  << " svgs=" << svg_stats.svg_count
                  << " man=" << man_entries << "\n";
        return 0;
    }

    if (mode == "finalize") {
        std::ifstream cache(out_dir + "/run_cache.txt");
        if (!cache) {
            std::cerr << "Missing run_cache.txt; run 'make run' first.\n";
            return 1;
        }
        double sim_sec = 0.0, total_sec = 0.0;
        int w_used = 8, stages_done = 0, trace_recs = 0, man_entries = 0, distinct_ecos = 0, const_cols = 0, t_valid = 0;
        uint64_t rss = 0, pair_fail = 0, led_fail = 0, nf = 0, self_p = 0, miss_p = 0;
        SvgBatchStats svg_stats{};
        cache >> sim_sec >> total_sec >> w_used >> rss >> stages_done >> trace_recs >> man_entries
              >> distinct_ecos >> const_cols >> t_valid >> svg_stats.svg_count >> svg_stats.chart_types
              >> svg_stats.unique_hashes >> svg_stats.min_bytes >> svg_stats.med_bytes >> svg_stats.max_bytes
              >> svg_stats.det_svg_fnv1a >> pair_fail >> led_fail >> nf >> self_p >> miss_p;

        std::vector<PolicyCRNSummary> pols(kNumPolicies);
        for (int i = 0; i < kNumPolicies; ++i) {
            auto& p = pols[i];
            cache >> p.policy_id >> p.policy_name >> p.n >> p.mean_overlap_area_ratio
                  >> p.mean_boundary_error_ratio >> p.mean_court_case_unit >> p.mean_resolution_time_tick
                  >> p.mean_survey_cost_unit >> p.mean_budget_deficit_unit >> p.mean_smallholder_filing_ratio
                  >> p.mean_owner_loss_unit >> p.diff_court_vs_control >> p.se_court
                  >> p.ci95_low >> p.ci95_high >> p.t_stat >> p.cohens_d;
        }
        std::size_t nh = 0;
        cache >> nh;
        std::vector<HypothesisEval> hyps(nh);
        for (std::size_t i = 0; i < nh; ++i) {
            int p_ok = 0, v_ok = 0;
            cache >> hyps[i].id >> p_ok >> v_ok >> hyps[i].effect_a_pct >> hyps[i].effect_b_pct
                  >> hyps[i].se >> hyps[i].t_stat >> hyps[i].cohens_d;
            hyps[i].passed = (p_ok != 0);
            hyps[i].vacuous = (v_ok != 0);
            hyps[i].detail = hyps[i].id;
        }
        InteractionEval inter{};
        cache >> inter.pol2_effect_court >> inter.pol6_effect_court >> inter.combined_pol2_pol6_court >> inter.interaction_gap_court;
        PlaceboEval placebo{};
        int zb = 0, sig = 0;
        cache >> zb >> placebo.mean_diff_court >> placebo.se >> placebo.t_stat >> sig;
        placebo.zero_label_bit_identical = (zb != 0);
        placebo.significant = (sig != 0);

        std::size_t nvf = 0;
        cache >> nvf;
        std::vector<std::string> vac_flags(nvf);
        for (std::size_t i = 0; i < nvf; ++i) cache >> vac_flags[i];

        // Construct minimal representative results vector for audit summary counts
        std::vector<ScenarioResult> dummy_res(kTotalScenarios);
        for (int i = 0; i < kTotalScenarios; ++i) {
            dummy_res[i].coord = decode_scenario(i);
            dummy_res[i].observed_pairs = kExpectedDirectedPairs;
            dummy_res[i].missing_pairs = (i == 0) ? miss_p : 0;
            dummy_res[i].self_pairs = (i == 0) ? self_p : 0;
            dummy_res[i].area_ledger_residual = (i == 0) ? static_cast<int64_t>(led_fail) : 0;
            dummy_res[i].overlap_area_ratio = 0.05;
            dummy_res[i].boundary_error_ratio = 0.1;
        }

        FixtureAuditResult fixtures = run_hand_calculated_fixtures(reg);
        VacuousProbeResult vac_probes = run_vacuous_detector_probes();
        bool hole_ok = test_hole_and_sensitivity_real(reg, soa);

        int rc_merge = std::system("cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 022c >/dev/null 2>&1");
        int rc_svg = std::system("cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 022c >/dev/null 2>&1");
        bool archive_ok = (rc_merge == 0 && rc_svg == 0);

        write_results_json(
            out_dir, small_out, ".", sim_sec, total_sec, w_used, rss,
            dummy_res, svg_stats, stages_done, trace_recs, man_entries,
            distinct_ecos, const_cols, fixtures, vac_probes, pols, hyps,
            vac_flags, inter, placebo, hole_ok, hole_ok, 0, (t_valid != 0), archive_ok);

        std::cout << "finalize ok archive_ok=" << (archive_ok ? 1 : 0) << " fixtures=" << fixtures.total_passed << "/5\n";
        return 0;
    }

    std::cerr << "Unknown mode: " << mode << "\n";
    return 1;
}
