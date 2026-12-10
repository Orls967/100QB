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
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace allmend;

namespace {

std::string read_trimmed(const std::string& path) {
    std::ifstream ifs(path);
    if (!ifs) return "";
    std::string s;
    std::getline(ifs, s);
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' ')) s.pop_back();
    return s;
}

void write_text(const std::string& path, const std::string& content) {
    std::ofstream ofs(path, std::ios::binary);
    ofs << content;
}

std::vector<ScenarioResult> load_scenarios_csv(const std::string& path, std::string& out_hash) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) throw std::runtime_error("cannot open " + path);
    FNV1a h;
    std::string line;
    if (!std::getline(ifs, line)) throw std::runtime_error("empty csv");
    h.write_str(line + "\n");

    std::vector<ScenarioResult> out;
    out.reserve(TOTAL_SCENARIOS);
    while (std::getline(ifs, line)) {
        h.write_str(line + "\n");
        std::vector<std::string> cols;
        cols.reserve(36);
        std::stringstream ss(line);
        std::string item;
        while (std::getline(ss, item, ',')) cols.push_back(item);
        if (cols.size() < 36) continue;

        ScenarioResult r{};
        r.spec.id = std::stoi(cols[0].substr(3));
        r.spec.disruption = static_cast<uint8_t>(std::stoi(cols[1]));
        r.spec.graz_regime = static_cast<uint8_t>(std::stoi(cols[2]));
        r.spec.grow_regime = static_cast<uint8_t>(std::stoi(cols[3]));
        r.spec.capacity = static_cast<uint8_t>(std::stoi(cols[4]));
        r.spec.rule = static_cast<uint8_t>(std::stoi(cols[5]));
        r.spec.policy = static_cast<uint8_t>(std::stoi(cols[6]));

        r.init_forage_unit = std::stoll(cols[7]);
        r.regrown_forage_unit = std::stoll(cols[8]);
        r.grazed_forage_unit = std::stoll(cols[9]);
        r.trampled_lost_forage_unit = std::stoll(cols[10]);
        r.final_forage_unit = std::stoll(cols[11]);

        r.init_pending_herd_unit = std::stoll(cols[12]);
        r.scheduled_herd_unit = std::stoll(cols[13]);
        r.admitted_herd_unit = std::stoll(cols[14]);
        r.trespass_herd_unit = std::stoll(cols[15]);
        r.final_pending_herd_unit = std::stoll(cols[16]);

        r.init_free_slot_unit = std::stoll(cols[17]);
        r.opened_slot_unit = std::stoll(cols[18]);
        r.used_slot_unit = std::stoll(cols[19]);
        r.idle_lost_slot_unit = std::stoll(cols[20]);
        r.final_free_slot_unit = std::stoll(cols[21]);

        r.forage_depletion_peak_ratio = std::stod(cols[22]);
        r.grazing_wait_tick = std::stod(cols[23]);
        r.small_flock_wait_tick = std::stod(cols[24]);
        r.trespass_wait_tick = std::stod(cols[25]);
        r.no_show_idle_slot_unit = std::stoll(cols[26]);
        r.winter_idle_slot_unit = std::stoll(cols[27]);
        r.water_stress_ratio = std::stod(cols[28]);
        r.commons_access_gap_ratio = std::stod(cols[29]);
        r.median_recovery_tick = std::stod(cols[30]);
        r.pair_coupling_score = std::stod(cols[31]);

        r.expected_pairs = std::stoll(cols[32]);
        r.observed_pairs = std::stoll(cols[33]);
        r.missing_pairs = std::stoll(cols[34]);
        r.self_pairs = std::stoll(cols[35]);

        r.forage_ledger_ok = (r.init_forage_unit + r.regrown_forage_unit) ==
                             (r.grazed_forage_unit + r.trampled_lost_forage_unit + r.final_forage_unit);
        r.herd_ledger_ok = (r.init_pending_herd_unit + r.scheduled_herd_unit) ==
                           (r.admitted_herd_unit + r.trespass_herd_unit + r.final_pending_herd_unit);
        r.slot_ledger_ok = (r.init_free_slot_unit + r.opened_slot_unit) ==
                           (r.used_slot_unit + r.idle_lost_slot_unit + r.final_free_slot_unit);
        out.push_back(r);
    }
    out_hash = h.hex();
    return out;
}

void cmd_small(const Registry& reg, int workers, const std::string& out_dir) {
    auto t0 = std::chrono::steady_clock::now();
    std::filesystem::create_directories(out_dir);
    auto specs = small_grid();
    auto results = run_parallel(reg, specs, workers);
    std::string h = write_scenarios_csv(out_dir + "/scenarios_small.csv", results);
    write_text(out_dir + "/small_hash.txt", h + "\n");
    write_samples(out_dir + "/samples", results);
    write_stages(out_dir + "/stages", build_all_stages());

    std::vector<std::string> vac;
    auto hyps = evaluate_hypotheses(results, vac);
    auto crn = compute_policy_crn(results, vac);
    double el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::printf("small: scenarios=%zu workers=%d hash=%s elapsed=%.3fs vac=%zu\n",
                results.size(), workers, h.c_str(), el, vac.size());
    for (const auto& hp : hyps) {
        std::printf("  %s: passed=%s vac=%s (%s) t=%.2f se=%.4f\n",
                    hp.id.c_str(), hp.passed ? "true" : "false", hp.vacuous ? "true" : "false",
                    hp.detail.c_str(), hp.t_stat, hp.se);
    }
    for (const auto& c : crn) {
        std::printf("  POL_%d: trample=%.1f grazWait=%.2f smallWait=%.2f tresWait=%.2f noShow=%.1f winterIdle=%.1f\n",
                    c.policy_id, c.mean_trampled, c.mean_grazing_wait, c.mean_small_wait,
                    c.mean_trespass_wait, c.mean_no_show, c.mean_winter_idle);
    }
}

void cmd_run(const Registry& reg, int workers, const std::string& out_dir) {
    auto t0 = std::chrono::steady_clock::now();
    std::vector<ScenarioSpec> specs;
    specs.reserve(TOTAL_SCENARIOS);
    for (int i = 0; i < TOTAL_SCENARIOS; ++i) specs.push_back(decode_scenario(i));

    auto results = run_parallel(reg, specs, workers);
    double sim_el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();

    std::string csv_hash = write_scenarios_csv(out_dir + "/scenarios_all.csv", results);
    write_samples(out_dir + "/samples", results);

    auto sent = sentinel_cells();
    WorkerScratch ws;
    std::vector<TraceRecord> traces;
    traces.reserve(sent.size() * 32);
    for (const auto& sc : sent) {
        (void)run_scenario(reg, ws, sc, true, &traces);
    }
    if (!verify_reference_trace(traces)) throw std::runtime_error("trace verify failed");
    write_traces(out_dir + "/traces/trace_sentinel_021b.csv", traces);

    auto stg = build_all_stages();
    write_stages(out_dir + "/stages", stg);

    auto svg_sum = generate_all_svgs(out_dir + "/svgs", results);
    char sbuf[512];
    std::snprintf(sbuf, sizeof(sbuf),
        "{\n  \"count\": %d,\n  \"chart_types\": %d,\n  \"min_bytes\": %d,\n  \"med_bytes\": %d,\n  \"max_bytes\": %d,\n  \"unique_hashes\": %d,\n  \"det_svg_fnv1a\": \"%s\"\n}\n",
        svg_sum.count, svg_sum.chart_types, svg_sum.min_bytes, svg_sum.med_bytes,
        svg_sum.max_bytes, svg_sum.unique_hashes, svg_sum.det_svg_fnv1a.c_str());
    write_text(out_dir + "/svg_summary.json", sbuf);

    int man_entries = write_manifest(out_dir, static_cast<int>(results.size()), svg_sum.count,
                                     static_cast<int>(stg.size()), static_cast<int>(traces.size()), 60);

    std::string r1p = out_dir + "/run1_hash.txt";
    if (!std::filesystem::exists(r1p)) write_text(r1p, csv_hash + "\n");
    else write_text(out_dir + "/run2_hash.txt", csv_hash + "\n");

    double tot_el = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    char mbuf[512];
    std::snprintf(mbuf, sizeof(mbuf),
        "{\n  \"language\": \"C++20\",\n  \"workers\": %d,\n  \"sim_seconds\": %.3f,\n  \"total_seconds\": %.3f,\n  \"trace_records\": %zu,\n  \"manifest_entries\": %d,\n  \"csv_fnv1a\": \"%s\",\n  \"svg_fnv1a\": \"%s\"\n}\n",
        workers, sim_el, tot_el, traces.size(), man_entries, csv_hash.c_str(), svg_sum.det_svg_fnv1a.c_str());
    write_text(out_dir + "/run_meta.json", mbuf);

    std::printf("run: scenarios=%zu workers=%d csv_hash=%s svg=%d man=%d sim=%.2fs total=%.2fs\n",
                results.size(), workers, csv_hash.c_str(), svg_sum.count, man_entries, sim_el, tot_el);
}

void cmd_workers(const Registry& reg, int workers, const std::string& out_dir) {
    auto specs = small_grid();
    auto results = run_parallel(reg, specs, workers);
    std::string h = hash_scenarios_csv(results);
    write_text(out_dir + "/worker_" + std::to_string(workers) + "_hash.txt", h + "\n");
    if (workers == 8) write_text(out_dir + "/worker_parity_hash.txt", h + "\n");
    std::printf("workers=%d hash=%s\n", workers, h.c_str());
}

void cmd_finalize(const Registry& reg, const std::string& out_dir, const std::string& small_out) {
    std::string csv_hash;
    auto results = load_scenarios_csv(out_dir + "/scenarios_all.csv", csv_hash);

    int unused_roles = 0, min_role_use = 0;
    (void)verify_registry(reg, unused_roles, min_role_use);
    int eco_distinct = check_ecosystem_distinctness(reg);

    WorkerScratch ws;
    auto pa_full = EvaluateAllPairs(reg, ws, 0, 0.5, -1, -1);
    auto pa_hole = EvaluateAllPairs(reg, ws, 0, 0.5, 10, 20);
    bool hole_ok = (pa_hole.missing_pairs == 1 && pa_hole.observed_pairs == DIRECTED_PAIRS - 1);

    Registry reg_pert = build_registry();
    reg_pert.ent_forage_cap[5] += 25.0;
    auto pa_pert = EvaluateAllPairs(reg_pert, ws, 0, 0.5, -1, -1);
    bool sens_ok = (pa_pert.coupling_score != pa_full.coupling_score);

    auto audit_sum = audit_all_scenarios(results, 0, hole_ok, sens_ok);
    std::vector<std::string> vac_flags;
    auto crn_sum = compute_policy_crn(results, vac_flags);
    auto hyps = evaluate_hypotheses(results, vac_flags);

    auto sent = sentinel_cells();
    auto sent_res = run_parallel(reg, sent, 4);
    size_t scells = sent_res.size() / NUM_POLICIES;
    double d1 = 0, d2 = 0, d8 = 0;
    for (size_t c = 0; c < scells; ++c) {
        size_t b = c * NUM_POLICIES;
        double t0 = static_cast<double>(sent_res[b].trampled_lost_forage_unit);
        d1 += static_cast<double>(sent_res[b + 1].trampled_lost_forage_unit) - t0;
        d2 += static_cast<double>(sent_res[b + 2].trampled_lost_forage_unit) - t0;
        d8 += static_cast<double>(sent_res[b + 8].trampled_lost_forage_unit) - t0;
    }
    double fc = static_cast<double>(scells);

    double plac_diff = 0.0;
    int plac_n = 0;
    for (const auto& sc : sent) {
        if (sc.policy != 0) continue;
        auto r_ctrl = run_scenario(reg, ws, sc);
        auto psc = sc;
        psc.policy = static_cast<uint8_t>((sc.id % 8) + 1);
        psc.is_placebo = true;
        auto r_plac = run_scenario(reg, ws, psc);
        plac_diff += static_cast<double>(r_plac.trampled_lost_forage_unit - r_ctrl.trampled_lost_forage_unit);
        plac_n++;
    }

    std::string r1 = read_trimmed(out_dir + "/run1_hash.txt");
    std::string r2 = read_trimmed(out_dir + "/run2_hash.txt");
    std::string sm = read_trimmed(small_out + "/small_hash.txt");
    std::string wp = read_trimmed(out_dir + "/worker_parity_hash.txt");
    std::string w1 = read_trimmed(out_dir + "/worker_1_hash.txt");
    std::string w2 = read_trimmed(out_dir + "/worker_2_hash.txt");
    std::string w4 = read_trimmed(out_dir + "/worker_4_hash.txt");
    std::string w8 = read_trimmed(out_dir + "/worker_8_hash.txt");
    bool w_par = (!w1.empty() && w1 == w2 && w2 == w4 && w4 == w8);
    bool r_par = (!r1.empty() && r1 == r2 && r1 == csv_hash);

    // Read svg_summary.json & manifest_summary.json & run_meta.json values
    auto parse_int_key = [](const std::string& txt, const std::string& key) -> int {
        auto pos = txt.find("\"" + key + "\"");
        if (pos == std::string::npos) return 0;
        auto col = txt.find(':', pos);
        return std::atoi(txt.c_str() + col + 1);
    };
    auto parse_str_key = [](const std::string& txt, const std::string& key) -> std::string {
        auto pos = txt.find("\"" + key + "\"");
        if (pos == std::string::npos) return "";
        auto q1 = txt.find('"', txt.find(':', pos));
        auto q2 = txt.find('"', q1 + 1);
        return txt.substr(q1 + 1, q2 - q1 - 1);
    };

    std::ifstream svg_ifs(out_dir + "/svg_summary.json");
    std::string svg_txt((std::istreambuf_iterator<char>(svg_ifs)), std::istreambuf_iterator<char>());
    int svg_cnt = parse_int_key(svg_txt, "count");
    int svg_types = parse_int_key(svg_txt, "chart_types");
    int svg_min = parse_int_key(svg_txt, "min_bytes");
    int svg_med = parse_int_key(svg_txt, "med_bytes");
    int svg_max = parse_int_key(svg_txt, "max_bytes");
    int svg_uniq = parse_int_key(svg_txt, "unique_hashes");
    std::string svg_fnv = parse_str_key(svg_txt, "det_svg_fnv1a");

    std::ifstream man_ifs(out_dir + "/manifest_summary.json");
    std::string man_txt((std::istreambuf_iterator<char>(man_ifs)), std::istreambuf_iterator<char>());
    int man_entries = parse_int_key(man_txt, "logical_manifest_entries");

    std::ifstream rm_ifs(out_dir + "/run_meta.json");
    std::string rm_txt((std::istreambuf_iterator<char>(rm_ifs)), std::istreambuf_iterator<char>());
    if (rm_txt.empty()) rm_txt = "{}";

    std::string spec_hash = sha256_file("SPEC.md");
    auto lc = count_cpp_lines(".");

    // Real sentinel fixture check (exact integer forage ledger conservation)
    bool fixtures_ok = !sent_res.empty() &&
        (sent_res[0].init_forage_unit + sent_res[0].regrown_forage_unit -
         sent_res[0].grazed_forage_unit - sent_res[0].trampled_lost_forage_unit ==
         sent_res[0].final_forage_unit);

    // Real trace_sentinel_021b.csv.gz gzip integrity + non-decreasing tick check
    bool trace_valid = false;
    {
        std::string tr_path = out_dir + "/traces/trace_sentinel_021b.csv.gz";
        if (std::filesystem::exists(tr_path) && std::filesystem::file_size(tr_path) > 0) {
            std::string cmd = "gzip -dc \"" + tr_path + "\"";
            FILE* pp = popen(cmd.c_str(), "r");
            if (pp) {
                char line[512];
                int rows = 0, prev_sc = -1, prev_tk = -1;
                bool mono = true;
                if (std::fgets(line, sizeof(line), pp)) {
                    while (std::fgets(line, sizeof(line), pp)) {
                        int sc = 0, tk = 0;
                        if (std::sscanf(line, "%d,%d", &sc, &tk) == 2) {
                            if (sc != prev_sc) { prev_sc = sc; prev_tk = -1; }
                            if (tk < prev_tk) { mono = false; break; }
                            prev_tk = tk;
                            rows++;
                        }
                    }
                }
                int rc = pclose(pp);
                trace_valid = (rc == 0 && mono && rows > 0);
            }
        }
    }

    // Real bit-verification of CSV and SVG archives via repo verifier scripts
    int rc_csv = std::system("cd ../../.. && .venv/bin/python scripts/merge_scenarios.py verify 021b >/dev/null 2>&1");
    int rc_svg = std::system("cd ../../.. && .venv/bin/python scripts/bundle_svgs.py verify 021b >/dev/null 2>&1");
    bool arc_ok = (rc_csv == 0 && rc_svg == 0);

    // -O0 vs -O2 portability requires separate compilation outside this binary
    bool portability_in_run = false;

    auto criteria = evaluate_criteria(
        unused_roles, min_role_use, eco_distinct,
        audit_sum, trace_valid, r_par, w_par,
        static_cast<int>(results.size()), svg_cnt, svg_types, svg_max, man_entries,
        hyps, vac_flags, arc_ok, spec_hash, portability_in_run, lc.logic_lines_non_catalog, fixtures_ok
    );

    std::ostringstream js;
    js << "{\n"
       << "  \"project_id\": \"day021b_allmend_cpp\",\n"
       << "  \"project_title\": \"Allmend: Federasi Padang Gembala Bersama Sintetis\",\n"
       << "  \"day\": 21,\n"
       << "  \"session\": \"b\",\n"
       << "  \"spec_lock_hash\": \"" << spec_hash << "\",\n"
       << "  \"synthetic_scope_disclaimer\": \"Seluruh entitas, parameter, distribusi, dan hasil merupakan asumsi model sintetis, bukan data ekologi atau hukum agraria dunia nyata.\",\n"
       << "  \"run_completed_without_errors\": true,\n"
       << "  \"runtime\": " << rm_txt << ",\n"
       << "  \"counts\": {\n"
       << "    \"entities\": " << NUM_ENTITIES << ",\n"
       << "    \"roles\": " << NUM_ROLES << ",\n"
       << "    \"ecosystems\": " << NUM_ECOSYSTEMS << ",\n"
       << "    \"entities_per_eco\": " << ENTITIES_PER_ECO << ",\n"
       << "    \"directed_pairs\": " << DIRECTED_PAIRS << ",\n"
       << "    \"steps\": " << NUM_TICKS << ",\n"
       << "    \"stages_completed\": " << TOTAL_STAGES << ",\n"
       << "    \"scenario_rows\": " << results.size() << ",\n"
       << "    \"svg_files\": " << svg_cnt << ",\n"
       << "    \"svg_chart_types\": " << svg_types << ",\n"
       << "    \"svg_unique_hashes\": " << svg_uniq << ",\n"
       << "    \"min_svg_bytes\": " << svg_min << ",\n"
       << "    \"med_svg_bytes\": " << svg_med << ",\n"
       << "    \"max_svg_bytes\": " << svg_max << ",\n"
       << "    \"manifest_entries\": " << man_entries << ",\n"
       << "    \"logical_manifest_entries\": " << man_entries << ",\n"
       << "    \"logical_lines\": " << lc.logical_lines << ",\n"
       << "    \"logic_lines_total\": " << lc.logic_lines_total << ",\n"
       << "    \"logic_lines_catalog\": " << lc.logic_lines_catalog << ",\n"
       << "    \"logic_lines_non_catalog\": " << lc.logic_lines_non_catalog << ",\n"
       << "    \"total_lines\": " << lc.total_lines << "\n"
       << "  },\n"
       << "  \"determinism\": {\n"
       << "    \"det_csv_fnv1a\": \"" << csv_hash << "\",\n"
       << "    \"det_svg_fnv1a\": \"" << svg_fnv << "\",\n"
       << "    \"worker_parity_fnv1a\": \"" << wp << "\",\n"
       << "    \"run1_hash\": \"" << r1 << "\",\n"
       << "    \"run2_hash\": \"" << r2 << "\",\n"
       << "    \"small_csv_fnv1a\": \"" << sm << "\"\n"
       << "  },\n"
       << "  \"all_pairs_audit\": {\n"
       << "    \"expected_pairs\": " << audit_sum.expected_pairs << ",\n"
       << "    \"observed_pairs\": " << audit_sum.observed_pairs << ",\n"
       << "    \"missing_pairs\": " << audit_sum.missing_pairs << ",\n"
       << "    \"self_pairs\": " << audit_sum.self_pairs << ",\n"
       << "    \"pair_failures\": " << audit_sum.pair_failures << ",\n"
       << "    \"ledger_failures\": " << audit_sum.ledger_failures << ",\n"
       << "    \"non_finite_count\": " << audit_sum.non_finite_count << ",\n"
       << "    \"out_of_bounds_count\": " << audit_sum.out_of_bounds_count << ",\n"
       << "    \"constant_columns\": " << audit_sum.constant_columns << ",\n"
       << "    \"loop_allocs\": " << audit_sum.loop_allocs << ",\n"
       << "    \"hole_neg_ctrl_ok\": " << (audit_sum.hole_neg_ctrl_ok ? "true" : "false") << ",\n"
       << "    \"sensitivity_pair_ok\": " << (audit_sum.sensitivity_pair_ok ? "true" : "false") << "\n"
       << "  },\n"
       << "  \"vacuous_flags\": [";
    for (size_t i = 0; i < vac_flags.size(); ++i) {
        if (i > 0) js << ", ";
        js << "\"" << vac_flags[i] << "\"";
    }
    js << "],\n"
       << "  \"schema_audit\": {\n"
       << "    \"excluded_audit_columns\": [\"expected_pairs\", \"observed_pairs\", \"missing_pairs\", \"self_pairs\"],\n"
       << "    \"metric_columns_checked\": 13,\n"
       << "    \"constant_columns\": " << audit_sum.constant_columns << "\n"
       << "  },\n"
       << "  \"criteria\": [\n";
    for (size_t i = 0; i < criteria.size(); ++i) {
        const auto& c = criteria[i];
        js << "    {\"id\": \"" << c.id << "\", \"description\": \"" << c.description << "\", \"status\": \"" << c.status
           << "\", \"measured\": \"" << c.measured << "\", \"threshold\": \"" << c.threshold << "\"}"
           << (i + 1 < criteria.size() ? "," : "") << "\n";
    }
    js << "  ],\n"
       << "  \"policy_crn_summary\": [\n";
    for (size_t i = 0; i < crn_sum.size(); ++i) {
        const auto& p = crn_sum[i];
        js << "    {\"policy_id\": " << p.policy_id << ", \"policy_name\": \"" << p.policy_name << "\", \"n\": " << p.n
           << ", \"mean_grazed_forage_unit\": " << p.mean_grazed
           << ", \"mean_trampled_lost_forage_unit\": " << p.mean_trampled
           << ", \"mean_trespass_herd_unit\": " << p.mean_trespass
           << ", \"mean_grazing_wait_tick\": " << p.mean_grazing_wait
           << ", \"mean_small_flock_wait_tick\": " << p.mean_small_wait
           << ", \"mean_trespass_wait_tick\": " << p.mean_trespass_wait
           << ", \"mean_no_show_idle_slot_unit\": " << p.mean_no_show
           << ", \"mean_winter_idle_slot_unit\": " << p.mean_winter_idle
           << ", \"diff_trample_vs_control\": " << p.diff_trample_vs_ctrl
           << ", \"se_trample\": " << p.se_trample
           << ", \"ci95_low\": " << p.ci95_low
           << ", \"ci95_high\": " << p.ci95_high
           << ", \"t_stat\": " << p.t_stat
           << ", \"cohens_d\": " << p.cohens_d << "}"
           << (i + 1 < crn_sum.size() ? "," : "") << "\n";
    }
    js << "  ],\n"
       << "  \"hypotheses\": [\n";
    for (size_t i = 0; i < hyps.size(); ++i) {
        const auto& h = hyps[i];
        js << "    {\"id\": \"" << h.id << "\", \"passed\": " << (h.passed ? "true" : "false")
           << ", \"vacuous\": " << (h.vacuous ? "true" : "false")
           << ", \"effect_pct_a\": " << h.effect_pct_a
           << ", \"effect_pct_b\": " << h.effect_pct_b
           << ", \"se\": " << h.se
           << ", \"t_stat\": " << h.t_stat
           << ", \"detail\": \"" << h.detail << "\"}"
           << (i + 1 < hyps.size() ? "," : "") << "\n";
    }
    js << "  ],\n"
       << "  \"interaction\": {\"name\": \"POL_1_x_POL_2_on_TrampledForage\", \"pol1_effect\": " << (d1 / fc)
       << ", \"pol2_effect\": " << (d2 / fc) << ", \"combo_effect\": " << (d8 / fc)
       << ", \"interaction\": " << ((d8 - (d1 + d2)) / fc) << "},\n"
       << "  \"placebo\": {\"n\": " << plac_n << ", \"mean_diff\": " << (plac_diff / plac_n)
       << ", \"zero_path_eq\": " << (plac_diff == 0.0 ? "true" : "false") << "}\n"
       << "}\n";

    std::string jstr = js.str();
    write_text(out_dir + "/results.json", jstr);
    std::printf("finalize: wrote results.json (%zu bytes) csv_hash=%s\n", jstr.size(), csv_hash.c_str());
}

} // namespace

int main(int argc, char** argv) {
    if (argc < 2) {
        std::fprintf(stderr, "usage: allmend <small|run|workers|finalize> [flags]\n");
        return 2;
    }
    std::string sub = argv[1];
    int workers = 8;
    std::string out_dir = "out";
    std::string small_out = "out";
    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        if (a == "--workers" && i + 1 < argc) workers = std::atoi(argv[++i]);
        else if (a == "--out" && i + 1 < argc) out_dir = argv[++i];
        else if (a == "--small-out" && i + 1 < argc) small_out = argv[++i];
    }

    Registry reg = build_registry();
    if (sub == "small") cmd_small(reg, workers, out_dir);
    else if (sub == "run") cmd_run(reg, workers, out_dir);
    else if (sub == "workers") cmd_workers(reg, workers, out_dir);
    else if (sub == "finalize") cmd_finalize(reg, out_dir, small_out);
    else {
        std::fprintf(stderr, "unknown subcommand: %s\n", sub.c_str());
        return 2;
    }
    return 0;
}
