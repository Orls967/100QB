#include "output.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "rng.hpp"

namespace transhumance {

std::string compute_results_hash(const std::vector<ScenarioResult>& results) {
    Fnv1a h;
    for (const auto& r : results) {
        const std::string row = scenario_csv_row(r, true);
        h.write_str(row);
        h.write_str("\n");
    }
    return h.hex();
}

void ensure_dir(const std::string& path) {
    std::filesystem::create_directories(path);
}

void write_scenarios_csv(
    const std::string& path,
    const std::vector<ScenarioResult>& results,
    bool include_scenario_col) {
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs) {
        throw std::runtime_error("failed to open csv for writing: " + path);
    }
    ofs << scenario_csv_header(include_scenario_col) << "\n";
    for (const auto& r : results) {
        ofs << scenario_csv_row(r, include_scenario_col) << "\n";
    }
}

void write_sample_csvs(
    const std::string& samples_dir,
    const std::vector<ScenarioResult>& results) {
    ensure_dir(samples_dir);
    const std::vector<std::size_t> indices = select_sample_indices();
    for (std::size_t k = 0; k < indices.size(); ++k) {
        const std::size_t idx = indices[k];
        if (idx >= results.size()) {
            continue;
        }
        char fname[64];
        std::snprintf(fname, sizeof(fname), "sc_%05zu.csv", k);
        const std::string full = samples_dir + "/" + fname;
        std::ofstream ofs(full, std::ios::binary);
        if (!ofs) {
            throw std::runtime_error("failed to open sample csv: " + full);
        }
        ofs << scenario_csv_header(false) << "\n";
        ofs << scenario_csv_row(results[idx], false) << "\n";
    }
}

void write_trace_archive_json(
    const std::string& path,
    const std::vector<TraceRecord>& traces) {
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs) {
        throw std::runtime_error("failed to open trace archive: " + path);
    }
    ofs << "{\n  \"count\": " << traces.size() << ",\n  \"events\": [\n";
    const std::size_t limit = std::min<std::size_t>(traces.size(), 600);
    for (std::size_t i = 0; i < limit; ++i) {
        ofs << "    {\"scenario\": \"" << traces[i].scenario
            << "\", \"tick\": " << traces[i].tick
            << ", \"event\": \"" << traces[i].event << "\"}";
        if (i + 1 < limit) {
            ofs << ",";
        }
        ofs << "\n";
    }
    ofs << "  ]\n}\n";
}

void write_text_file(const std::string& path, const std::string& content) {
    std::ofstream ofs(path, std::ios::binary);
    if (!ofs) {
        throw std::runtime_error("failed to open file: " + path);
    }
    ofs << content;
}

namespace {

void write_contrast_json(
    std::ostringstream& oss,
    const std::string& key,
    const MetricContrast& mc,
    bool trailing_comma) {
    oss << "      \"" << key << "\": {\n"
        << "        \"metric\": \"" << mc.metric_name << "\",\n"
        << "        \"n_ctrl\": " << mc.n_ctrl << ",\n"
        << "        \"n_treat\": " << mc.n_treat << ",\n"
        << "        \"mean_ctrl\": " << std::fixed << std::setprecision(6) << mc.mean_ctrl << ",\n"
        << "        \"mean_treat\": " << mc.mean_treat << ",\n"
        << "        \"abs_diff\": " << mc.abs_diff << ",\n"
        << "        \"rel_pct\": " << mc.rel_pct << ",\n"
        << "        \"ci95_low_pct\": " << mc.ci95_low_pct << ",\n"
        << "        \"ci95_high_pct\": " << mc.ci95_high_pct << ",\n"
        << "        \"welch_t\": " << mc.welch_t << ",\n"
        << "        \"passed_threshold\": " << (mc.passed_threshold ? "true" : "false") << "\n"
        << "      }" << (trailing_comma ? "," : "") << "\n";
}

void write_hyp_json(
    std::ostringstream& oss,
    const HypothesisReport& h,
    bool trailing_comma) {
    oss << "    {\n"
        << "      \"id\": \"" << h.id << "\",\n"
        << "      \"scope\": \"" << h.scope << "\",\n"
        << "      \"corroborated\": " << (h.corroborated ? "true" : "false") << ",\n";
    write_contrast_json(oss, "primary", h.primary, true);
    write_contrast_json(oss, "secondary", h.secondary, false);
    oss << "    }" << (trailing_comma ? "," : "") << "\n";
}

} // namespace

void write_results_json(
    const std::string& path,
    const RegistryAudit& reg_audit,
    bool trace_ok,
    const AllStatsReport& stats,
    const std::string& hash_hex,
    std::size_t scenario_count,
    double elapsed_ms,
    std::size_t workers) {
    std::ostringstream oss;
    oss << "{\n"
        << "  \"project\": \"day018d_transhumance_cpp\",\n"
        << "  \"concept\": \"S22\",\n"
        << "  \"scale\": \"11e15\",\n"
        << "  \"scenario_count\": " << scenario_count << ",\n"
        << "  \"workers\": " << workers << ",\n"
        << "  \"elapsed_ms\": " << std::fixed << std::setprecision(3) << elapsed_ms << ",\n"
        << "  \"results_hash\": \"" << hash_hex << "\",\n"
        << "  \"registry_audit\": {\n"
        << "    \"entities\": " << reg_audit.entities << ",\n"
        << "    \"roles\": " << reg_audit.roles << ",\n"
        << "    \"ecosystems\": " << reg_audit.ecosystems << ",\n"
        << "    \"unused_roles\": " << reg_audit.unused_roles << ",\n"
        << "    \"min_role_usage\": " << reg_audit.min_role_usage << ",\n"
        << "    \"invalid_entities\": " << reg_audit.invalid_entities << ",\n"
        << "    \"ok\": " << (reg_audit.ok ? "true" : "false") << "\n"
        << "  },\n"
        << "  \"trace_audit_ok\": " << (trace_ok ? "true" : "false") << ",\n"
        << "  \"aggregates\": {\n"
        << "    \"max_conservation_residual\": " << std::setprecision(6) << stats.max_conservation_residual << ",\n"
        << "    \"mean_observed_pairs\": " << stats.mean_observed_pairs << ",\n"
        << "    \"mean_missing_pairs\": " << stats.mean_missing_pairs << ",\n"
        << "    \"mean_self_pairs\": " << stats.mean_self_pairs << ",\n"
        << "    \"mean_habitat_connectivity\": " << stats.mean_habitat_connectivity << "\n"
        << "  },\n"
        << "  \"hypotheses\": [\n";
    write_hyp_json(oss, stats.h1, true);
    write_hyp_json(oss, stats.h2, true);
    write_hyp_json(oss, stats.h3, false);
    oss << "  ],\n"
        << "  \"interaction_pol1_pol2\": {\n"
        << "    \"pol0_collision\": " << stats.interaction.pol0_collision << ",\n"
        << "    \"pol1_collision\": " << stats.interaction.pol1_collision << ",\n"
        << "    \"pol2_collision\": " << stats.interaction.pol2_collision << ",\n"
        << "    \"pol8_collision\": " << stats.interaction.pol8_collision << ",\n"
        << "    \"expected_additive_collision\": " << stats.interaction.expected_additive_collision << ",\n"
        << "    \"interaction_delta_collision\": " << stats.interaction.interaction_delta_collision << ",\n"
        << "    \"pol0_safe\": " << stats.interaction.pol0_safe << ",\n"
        << "    \"pol1_safe\": " << stats.interaction.pol1_safe << ",\n"
        << "    \"pol2_safe\": " << stats.interaction.pol2_safe << ",\n"
        << "    \"pol8_safe\": " << stats.interaction.pol8_safe << ",\n"
        << "    \"expected_additive_safe\": " << stats.interaction.expected_additive_safe << ",\n"
        << "    \"interaction_delta_safe\": " << stats.interaction.interaction_delta_safe << "\n"
        << "  }\n"
        << "}\n";
    write_text_file(path, oss.str());
}

} // namespace transhumance
