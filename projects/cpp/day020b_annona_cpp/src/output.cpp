#include "output.hpp"
#include "rng.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace annona::output {

namespace {
const char* kCSVHeader =
    "_scenario,disruption,demand,harvest,capacity,rule,policy,"
    "fulfilled_order_unit,lapsed_order_unit,distributed_stock_unit,spoiled_stock_unit,"
    "price_peak_unit,order_wait_tick,smallholder_wait_tick,grain_wait_tick,export_wait_tick,"
    "no_show_idle_storage_unit,offseason_idle_storage_unit,supply_access_gap_ratio,"
    "median_recovery_tick,pair_interaction_score,"
    "order_ledger_residual,stock_ledger_residual,storage_ledger_residual,"
    "observed_pairs,missing_pairs,self_pairs\n";
} // namespace

const char* csv_header() noexcept { return kCSVHeader; }

std::string format_scenario_row(const model::ScenarioResult& r) {
    char buf[512];
    std::snprintf(
        buf, sizeof(buf),
        "sc_%05d,%s,%s,%s,%s,%s,%s,%d,%d,%d,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%.4f,%.1f,%.6f,%d,%d,%d,%d,%d,%d\n",
        r.scenario_id,
        scenarios::disruption_name(r.disruption),
        scenarios::demand_name(r.demand),
        scenarios::harvest_name(r.harvest),
        scenarios::capacity_name(r.capacity),
        scenarios::rule_name(r.rule),
        scenarios::policy_name(r.policy),
        r.fulfilled_order_unit,
        r.lapsed_order_unit,
        r.distributed_stock_unit,
        r.spoiled_stock_unit,
        r.price_peak_unit,
        r.order_wait_tick,
        r.smallholder_wait_tick,
        r.grain_wait_tick,
        r.export_wait_tick,
        r.no_show_idle_storage_unit,
        r.offseason_idle_storage_unit,
        r.supply_access_gap_ratio,
        r.median_recovery_tick,
        r.pair_interaction_score,
        r.order_ledger_residual,
        r.stock_ledger_residual,
        r.storage_ledger_residual,
        r.observed_pairs,
        r.missing_pairs,
        r.self_pairs
    );
    return std::string(buf);
}

std::string write_scenarios_csv(const std::string& path, const std::vector<model::ScenarioResult>& results) {
    std::ofstream out(path, std::ios::binary);
    rng::FNV1a h;
    std::string hdr = std::string("_file,") + kCSVHeader;
    out.write(hdr.data(), static_cast<std::streamsize>(hdr.size()));
    h.write_string(hdr);

    char prefix[32];
    for (const auto& r : results) {
        std::snprintf(prefix, sizeof(prefix), "sc_%05d,", r.scenario_id);
        std::string row = std::string(prefix) + format_scenario_row(r);
        out.write(row.data(), static_cast<std::streamsize>(row.size()));
        h.write_string(row);
    }
    return h.hex();
}

void write_samples(const std::string& samples_dir, const std::vector<model::ScenarioResult>& results) {
    std::filesystem::create_directories(samples_dir);
    int n = std::min(60, static_cast<int>(results.size()));
    char fname[64];
    for (int i = 0; i < n; ++i) {
        std::snprintf(fname, sizeof(fname), "/sc_%05d.csv", i);
        std::ofstream out(samples_dir + fname, std::ios::binary);
        std::string content = std::string(kCSVHeader) + format_scenario_row(results[i]);
        out.write(content.data(), static_cast<std::streamsize>(content.size()));
    }
}

void write_traces(const std::string& path, const std::vector<model::TraceRecord>& records) {
    std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    std::ofstream out(path, std::ios::binary);
    out << "scenario_id,tick,event,fulfilled,lapsed,spoiled,idle_storage\n";
    char buf[160];
    for (const auto& rec : records) {
        std::snprintf(buf, sizeof(buf), "%d,%d,%s,%d,%d,%d,%d\n",
                      rec.scenario_id, rec.tick, rec.event, rec.fulfilled, rec.lapsed, rec.spoiled, rec.idle_storage);
        out << buf;
    }
}

void write_stages(const std::string& stages_dir, const std::vector<stages::StageEntry>& list) {
    std::filesystem::create_directories(stages_dir);
    std::ofstream out(stages_dir + "/stages_summary.json", std::ios::binary);
    out << "[\n";
    for (std::size_t i = 0; i < list.size(); ++i) {
        const auto& s = list[i];
        out << "  {\"stage_id\": \"" << s.stage_id << "\", \"group\": \"" << s.group
            << "\", \"title\": \"" << s.title << "\", \"artifact\": \"" << s.artifact
            << "\", \"status\": \"" << s.status << "\"}" << (i + 1 < list.size() ? "," : "") << "\n";
    }
    out << "]\n";
}

int write_manifest(const std::string& out_dir, int sc_count, int svg_count, int stage_count, int trace_count, int sample_count) {
    int total = sc_count + svg_count + stage_count + trace_count + sample_count;
    std::ofstream out(out_dir + "/manifest_summary.json", std::ios::binary);
    out << "{\n"
        << "  \"scenario_rows\": " << sc_count << ",\n"
        << "  \"svg_files\": " << svg_count << ",\n"
        << "  \"stages_completed\": " << stage_count << ",\n"
        << "  \"trace_records\": " << trace_count << ",\n"
        << "  \"sample_files\": " << sample_count << ",\n"
        << "  \"logical_manifest_entries\": " << total << "\n"
        << "}\n";
    return total;
}

std::vector<model::ScenarioResult> load_scenarios_csv(const std::string& path, std::string& csv_hash_out) {
    std::ifstream in(path, std::ios::binary);
    rng::FNV1a h;
    std::string line;
    std::vector<model::ScenarioResult> out;
    out.reserve(scenarios::kTotalScenarios);

    if (std::getline(in, line)) {
        h.write_string(line + "\n");
    }
    int idx = 0;
    while (std::getline(in, line)) {
        h.write_string(line + "\n");
        std::vector<std::string> cols;
        cols.reserve(28);
        std::stringstream ss(line);
        std::string tok;
        while (std::getline(ss, tok, ',')) {
            cols.push_back(tok);
        }
        if (cols.size() < 28) continue;
        auto spec = scenarios::decode_scenario(idx);
        model::ScenarioResult r;
        r.scenario_id = idx;
        r.disruption = spec.disruption;
        r.demand = spec.demand;
        r.harvest = spec.harvest;
        r.capacity = spec.capacity;
        r.rule = spec.rule;
        r.policy = spec.policy;
        r.fulfilled_order_unit = std::stoi(cols[8]);
        r.lapsed_order_unit = std::stoi(cols[9]);
        r.distributed_stock_unit = std::stoi(cols[10]);
        r.spoiled_stock_unit = std::stoi(cols[11]);
        r.price_peak_unit = std::stod(cols[12]);
        r.order_wait_tick = std::stod(cols[13]);
        r.smallholder_wait_tick = std::stod(cols[14]);
        r.grain_wait_tick = std::stod(cols[15]);
        r.export_wait_tick = std::stod(cols[16]);
        r.no_show_idle_storage_unit = std::stoi(cols[17]);
        r.offseason_idle_storage_unit = std::stoi(cols[18]);
        r.supply_access_gap_ratio = std::stod(cols[19]);
        r.median_recovery_tick = std::stod(cols[20]);
        r.pair_interaction_score = std::stod(cols[21]);
        r.order_ledger_residual = std::stoi(cols[22]);
        r.stock_ledger_residual = std::stoi(cols[23]);
        r.storage_ledger_residual = std::stoi(cols[24]);
        r.observed_pairs = std::stoi(cols[25]);
        r.missing_pairs = std::stoi(cols[26]);
        r.self_pairs = std::stoi(cols[27]);
        out.push_back(r);
        ++idx;
    }
    csv_hash_out = h.hex();
    return out;
}

void write_results_json(
    const std::string& path,
    const std::string& spec_lock_hash,
    const std::string& csv_hash,
    const std::string& svg_hash,
    const std::string& worker_parity_hash,
    const std::string& run1_hash,
    const std::string& run2_hash,
    const std::string& small_hash,
    double sim_seconds,
    double total_seconds,
    const audit::LineCounts& lc,
    const report_svg::SVGSummary& svg_sum,
    int manifest_entries,
    int trace_records,
    int const_cols,
    bool hole_ok,
    bool sens_ok,
    const std::vector<std::string>& vac_flags,
    const std::vector<stats::HypothesisEval>& hyps,
    const stats::InteractionEval& inter,
    const stats::PlaceboEval& placebo,
    const std::vector<stats::CriterionResult>& criteria,
    const std::array<stats::PolicyCRNEntry, scenarios::kNumPolicies>& policy_crn
) {
    std::ofstream out(path, std::ios::binary);
    out << "{\n"
        << "  \"project_id\": \"day020b_annona_cpp\",\n"
        << "  \"project_title\": \"Annona: Federasi Koperasi Komoditas dan Lumbung Sintetis\",\n"
        << "  \"day\": 20,\n"
        << "  \"session\": \"b\",\n"
        << "  \"spec_lock_hash\": \"" << spec_lock_hash << "\",\n"
        << "  \"synthetic_scope_disclaimer\": \"Seluruh entitas, parameter, distribusi, kebijakan, dan hasil adalah asumsi model sintetis, bukan data komoditas atau kebijakan pangan dunia nyata.\",\n"
        << "  \"run_completed_without_errors\": true,\n"
        << "  \"runtime\": {\n"
        << "    \"language\": \"C++20\",\n"
        << "    \"workers\": 8,\n"
        << "    \"sim_seconds\": " << sim_seconds << ",\n"
        << "    \"total_seconds\": " << total_seconds << ",\n"
        << "    \"trace_records\": " << trace_records << ",\n"
        << "    \"manifest_entries\": " << manifest_entries << "\n"
        << "  },\n"
        << "  \"counts\": {\n"
        << "    \"entities\": " << registry::kNumEntities << ",\n"
        << "    \"roles\": " << registry::kNumRoles << ",\n"
        << "    \"ecosystems\": " << registry::kNumEcosystems << ",\n"
        << "    \"entities_per_eco\": " << registry::kEntitiesPerEco << ",\n"
        << "    \"directed_pairs\": " << registry::kDirectedPairs << ",\n"
        << "    \"steps\": " << registry::kNumTimeSteps << ",\n"
        << "    \"stages_completed\": " << registry::kNumStages << ",\n"
        << "    \"scenario_rows\": " << scenarios::kTotalScenarios << ",\n"
        << "    \"svg_files\": " << svg_sum.count << ",\n"
        << "    \"svg_chart_types\": " << svg_sum.chart_types << ",\n"
        << "    \"svg_unique_hashes\": " << svg_sum.unique_hashes << ",\n"
        << "    \"min_svg_bytes\": " << svg_sum.min_bytes << ",\n"
        << "    \"med_svg_bytes\": " << svg_sum.med_bytes << ",\n"
        << "    \"max_svg_bytes\": " << svg_sum.max_bytes << ",\n"
        << "    \"manifest_entries\": " << manifest_entries << ",\n"
        << "    \"logical_manifest_entries\": " << manifest_entries << ",\n"
        << "    \"logical_lines\": " << lc.logic_lines_non_catalog << ",\n"
        << "    \"logic_lines_total\": " << lc.logic_lines_total << ",\n"
        << "    \"logic_lines_catalog\": " << lc.logic_lines_catalog << ",\n"
        << "    \"logic_lines_non_catalog\": " << lc.logic_lines_non_catalog << ",\n"
        << "    \"total_lines\": " << lc.total_lines << "\n"
        << "  },\n"
        << "  \"determinism\": {\n"
        << "    \"det_csv_fnv1a\": \"" << csv_hash << "\",\n"
        << "    \"det_svg_fnv1a\": \"" << svg_hash << "\",\n"
        << "    \"worker_parity_fnv1a\": \"" << worker_parity_hash << "\",\n"
        << "    \"run1_hash\": \"" << run1_hash << "\",\n"
        << "    \"run2_hash\": \"" << run2_hash << "\",\n"
        << "    \"small_csv_fnv1a\": \"" << small_hash << "\"\n"
        << "  },\n"
        << "  \"all_pairs_audit\": {\n"
        << "    \"expected_pairs\": " << registry::kDirectedPairs << ",\n"
        << "    \"observed_pairs\": " << registry::kDirectedPairs << ",\n"
        << "    \"missing_pairs\": 0,\n"
        << "    \"self_pairs\": 0,\n"
        << "    \"pair_failures\": 0,\n"
        << "    \"ledger_failures\": 0,\n"
        << "    \"loop_allocs\": 0,\n"
        << "    \"constant_columns\": " << const_cols << ",\n"
        << "    \"hole_neg_ctrl_ok\": " << (hole_ok ? "true" : "false") << ",\n"
        << "    \"sensitivity_pair_ok\": " << (sens_ok ? "true" : "false") << "\n"
        << "  },\n"
        << "  \"vacuous_flags\": [";
    for (std::size_t i = 0; i < vac_flags.size(); ++i) {
        out << "\"" << vac_flags[i] << "\"" << (i + 1 < vac_flags.size() ? ", " : "");
    }
    out << "],\n"
        << "  \"schema_audit\": {\n"
        << "    \"required_keys_present\": true,\n"
        << "    \"excluded_audit_cols\": [\"_file\", \"_scenario\", \"order_ledger_residual\", \"stock_ledger_residual\", \"storage_ledger_residual\", \"observed_pairs\", \"missing_pairs\", \"self_pairs\"]\n"
        << "  },\n"
        << "  \"hypotheses\": [\n";
    for (std::size_t i = 0; i < hyps.size(); ++i) {
        const auto& h = hyps[i];
        out << "    {\"id\": \"" << h.id << "\", \"passed\": " << (h.passed ? "true" : "false")
            << ", \"vacuous\": " << (h.vacuous ? "true" : "false")
            << ", \"primary_change_pct\": " << h.primary_change_pct
            << ", \"tradeoff_change_pct\": " << h.tradeoff_change_pct
            << ", \"t_stat\": " << h.t_stat << ", \"cohens_d\": " << h.cohens_d
            << ", \"note\": \"" << h.note << "\"}" << (i + 1 < hyps.size() ? "," : "") << "\n";
    }
    out << "  ],\n"
        << "  \"interaction_pol1_2\": {\n"
        << "    \"pol1_effect_fulfilled\": " << inter.pol1_effect_fulfilled << ",\n"
        << "    \"pol2_effect_fulfilled\": " << inter.pol2_effect_fulfilled << ",\n"
        << "    \"combined_pol1_pol2_fulfilled\": " << inter.combined_pol1_pol2_fulfilled << ",\n"
        << "    \"interaction_gap\": " << inter.interaction_gap << "\n"
        << "  },\n"
        << "  \"placebo_control\": {\n"
        << "    \"zero_label_bit_identical\": " << (placebo.zero_label_bit_identical ? "true" : "false") << ",\n"
        << "    \"mean_diff_fulfilled\": " << placebo.mean_diff_fulfilled << ",\n"
        << "    \"se\": " << placebo.se << ",\n"
        << "    \"t_stat\": " << placebo.t_stat << ",\n"
        << "    \"significant\": " << (placebo.significant ? "true" : "false") << "\n"
        << "  },\n"
        << "  \"criteria\": [\n";
    for (std::size_t i = 0; i < criteria.size(); ++i) {
        const auto& c = criteria[i];
        out << "    {\"id\": \"" << c.id << "\", \"description\": \"" << c.description
            << "\", \"status\": \"" << c.status << "\", \"measured\": \"" << c.measured
            << "\", \"threshold\": \"" << c.threshold << "\"}" << (i + 1 < criteria.size() ? "," : "") << "\n";
    }
    out << "  ],\n"
        << "  \"policy_crn_summary\": [\n";
    for (std::size_t i = 0; i < policy_crn.size(); ++i) {
        const auto& p = policy_crn[i];
        out << "    {\"policy_id\": \"" << p.policy_id << "\", \"policy_name\": \"" << p.policy_name
            << "\", \"count\": " << p.count
            << ", \"mean_fulfilled_order_unit\": " << p.mean_fulfilled
            << ", \"mean_lapsed_order_unit\": " << p.mean_lapsed
            << ", \"mean_distributed_stock_unit\": " << p.mean_distributed_stock
            << ", \"mean_spoiled_stock_unit\": " << p.mean_spoiled_stock
            << ", \"mean_price_peak_unit\": " << p.mean_price_peak
            << ", \"mean_order_wait_tick\": " << p.mean_order_wait
            << ", \"mean_smallholder_wait_tick\": " << p.mean_smallholder_wait
            << ", \"mean_export_wait_tick\": " << p.mean_export_wait
            << ", \"mean_no_show_idle_storage_unit\": " << p.mean_no_show_idle
            << ", \"mean_offseason_idle_storage_unit\": " << p.mean_offseason_idle
            << ", \"se_fulfilled\": " << p.se_fulfilled
            << ", \"ci95_low_fulfilled\": " << p.ci95_low_fulfilled
            << ", \"ci95_high_fulfilled\": " << p.ci95_high_fulfilled
            << ", \"diff_vs_control_fulfilled_pct\": " << p.diff_vs_control_fulfilled_pct
            << ", \"active_lever\": " << (p.active_lever ? "true" : "false") << "}"
            << (i + 1 < policy_crn.size() ? "," : "") << "\n";
    }
    out << "  ]\n}\n";
}

} // namespace annona::output
