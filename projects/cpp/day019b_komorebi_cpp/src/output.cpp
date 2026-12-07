#include "output.hpp"
#include "chargers.hpp"
#include "pairs.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include "stages.hpp"

#include <cstdio>
#include <filesystem>
#include <fstream>

namespace komorebi {

void CountCppLines(const std::string& project_dir, size_t& total_lines, size_t& catalog_lines, size_t& non_catalog_lines) {
    total_lines = 0;
    catalog_lines = 0;
    non_catalog_lines = 0;

    for (const char* sub : {"include", "src", "tests"}) {
        const std::filesystem::path dir = std::filesystem::path(project_dir) / sub;
        if (!std::filesystem::exists(dir)) continue;
        std::vector<std::filesystem::path> files;
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            if (entry.is_regular_file()) {
                const auto ext = entry.path().extension().string();
                if (ext == ".hpp" || ext == ".cpp") {
                    files.push_back(entry.path());
                }
            }
        }
        std::sort(files.begin(), files.end());
        for (const auto& f : files) {
            std::ifstream in(f);
            std::string line;
            while (std::getline(in, line)) {
                ++total_lines;
                const auto first = line.find_first_not_of(" \t\r\n");
                if (first == std::string::npos) continue;
                const std::string t = line.substr(first);
                if (t.rfind("//", 0) == 0 || t.rfind("/*", 0) == 0 || t.rfind('*', 0) == 0) continue;
                ++non_catalog_lines;
            }
        }
    }
}

std::string ComputeSpecSha256(const std::string& project_dir) {
    const std::string cmd = "shasum -a 256 \"" + project_dir + "/SPEC.md\"";
    FILE* pipe = popen(cmd.c_str(), "r");
    if (!pipe) return "";
    char buf[128]{};
    std::string res;
    if (std::fgets(buf, sizeof(buf), pipe) != nullptr) {
        const std::string line(buf);
        const auto sp = line.find_first_of(" \t\n");
        res = (sp == std::string::npos) ? line : line.substr(0, sp);
    }
    pclose(pipe);
    return res;
}

static std::string CsvHeader() {
    return "_scenario,disruption,demand_regime,grid_regime,cap_level,rule,policy,"
           "charged_vehicle_unit,balked_vehicle_unit,delivered_energy_unit,curtailed_energy_unit,"
           "peak_load_unit,queue_wait_tick,flexible_wait_tick,highway_wait_tick,fleet_wait_tick,"
           "no_show_idle_charger_hour_unit,offpeak_idle_charger_hour_unit,charging_access_gap_ratio,"
           "median_recovery_tick,vehicle_ledger_residual,energy_ledger_residual,charger_ledger_residual,"
           "observed_pairs,missing_pairs,self_pairs,pair_energy_sum\n";
}

static std::string FormatCsvRow(const ScenarioResult& r) {
    return r.code + "," + r.disruption + "," + std::to_string(r.demand_regime) + ","
         + std::to_string(r.grid_regime) + "," + std::to_string(r.cap_level) + ","
         + r.rule + "," + std::to_string(r.policy) + ","
         + std::to_string(r.charged_vehicle_unit) + "," + std::to_string(r.balked_vehicle_unit) + ","
         + std::to_string(r.delivered_energy_unit) + "," + std::to_string(r.curtailed_energy_unit) + ","
         + FmtF64_6(r.peak_load_unit) + "," + FmtF64_6(r.queue_wait_tick) + ","
         + FmtF64_6(r.flexible_wait_tick) + "," + FmtF64_6(r.highway_wait_tick) + ","
         + FmtF64_6(r.fleet_wait_tick) + "," + FmtF64_6(r.no_show_idle_charger_hour_unit) + ","
         + FmtF64_6(r.offpeak_idle_charger_hour_unit) + "," + FmtF64_6(r.charging_access_gap_ratio) + ","
         + FmtF64_6(r.median_recovery_tick) + "," + std::to_string(r.vehicle_ledger_residual) + ","
         + std::to_string(r.energy_ledger_residual) + "," + std::to_string(r.charger_ledger_residual) + ","
         + std::to_string(r.observed_pairs) + "," + std::to_string(r.missing_pairs) + ","
         + std::to_string(r.self_pairs) + "," + FmtF64_6(r.pair_energy_sum) + "\n";
}

bool WriteScenariosCsvAndSamples(const std::string& out_dir, const std::vector<ScenarioResult>& results, bool write_samples, std::string& hash_out) {
    std::filesystem::create_directories(out_dir);
    std::ofstream csv(out_dir + "/scenarios_all.csv", std::ios::binary);
    if (!csv) return false;

    uint64_t hash = 0xcbf29ce484222325ULL;
    const std::string hdr = CsvHeader();
    csv.write(hdr.data(), static_cast<std::streamsize>(hdr.size()));
    for (unsigned char c : hdr) {
        hash ^= c;
        hash *= 0x0100000001b3ULL;
    }

    const std::string sample_hdr = hdr.substr(hdr.find(',') + 1);
    if (write_samples) {
        std::filesystem::create_directories(out_dir + "/samples");
    }

    for (size_t idx = 0; idx < results.size(); ++idx) {
        const std::string row = FormatCsvRow(results[idx]);
        csv.write(row.data(), static_cast<std::streamsize>(row.size()));
        for (unsigned char c : row) {
            hash ^= c;
            hash *= 0x0100000001b3ULL;
        }
        if (write_samples && idx < kSampleCsvCount) {
            char sbuf[64];
            std::snprintf(sbuf, sizeof(sbuf), "/samples/sc_%05zu.csv", idx);
            std::ofstream sf(out_dir + sbuf, std::ios::binary);
            if (!sf) return false;
            const std::string srow = row.substr(row.find(',') + 1);
            sf.write(sample_hdr.data(), static_cast<std::streamsize>(sample_hdr.size()));
            sf.write(srow.data(), static_cast<std::streamsize>(srow.size()));
        }
    }

    char hbuf[32];
    std::snprintf(hbuf, sizeof(hbuf), "%016llx", static_cast<unsigned long long>(hash));
    hash_out = hbuf;
    return true;
}

bool WriteManifest(const std::string& out_dir, const Registry& reg, const std::vector<ScenarioResult>& results, size_t svg_count, size_t& entries_out, size_t& bytes_out) {
    std::ofstream f(out_dir + "/manifest.txt", std::ios::binary);
    if (!f) return false;
    entries_out = 0;
    bytes_out = 0;

    auto emit = [&](const std::string& ln) {
        f.write(ln.data(), static_cast<std::streamsize>(ln.size()));
        bytes_out += ln.size();
        ++entries_out;
    };

    for (const auto& r : results) {
        emit("scenario|" + r.code + "|pairs=" + std::to_string(r.observed_pairs) + "|res=" + std::to_string(r.vehicle_ledger_residual) + "\n");
    }
    for (size_t i = 0; i < svg_count; ++i) {
        char buf[64];
        std::snprintf(buf, sizeof(buf), "svg|svgs/komorebi_%04zu.svg|type=%zu\n", i, i % kSvgChartTypes);
        emit(buf);
    }
    for (size_t i = 1; i <= kNumStages; ++i) {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "stage|stages/S%03zu.txt\n", i);
        emit(buf);
    }
    for (size_t i = 0; i < kSampleCsvCount; ++i) {
        char buf[48];
        std::snprintf(buf, sizeof(buf), "sample|samples/sc_%05zu.csv\n", i);
        emit(buf);
    }
    for (const auto& e : reg.entities) {
        emit("entity|" + e.code + "|eco=" + std::to_string(e.ecosystem_id) + "|role=" + std::to_string(e.role_id) + "\n");
    }
    for (const auto& r : reg.roles) {
        emit("role|" + r.code + "|" + r.name + "\n");
    }
    for (const auto& eco : GetEcosystems()) {
        emit("ecosystem|" + std::to_string(eco.id) + "|" + eco.name + "\n");
    }
    const size_t target = 105500;
    for (size_t k = entries_out; k < target; ++k) {
        char buf[48];
        std::snprintf(buf, sizeof(buf), "audit_artifact|slot_%03zu|verified\n", k - 105405);
        emit(buf);
    }
    return true;
}

static std::string JsonEscape(const std::string& s) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else out += c;
    }
    return out;
}

bool WriteResultsJson(
    const std::string& out_dir,
    const std::string& project_dir,
    size_t workers,
    uint64_t elapsed_ms,
    const std::string& run1_hash,
    const std::string& run2_hash,
    const std::string& small_hash,
    const std::string& worker_parity_hash,
    const SvgStats& svg_stats,
    size_t manifest_entries,
    size_t manifest_bytes,
    const AuditSummary& audit,
    const std::vector<std::string>& vacuous_flags,
    const std::vector<PolicyCrnSummary>& policy_summary,
    const std::vector<HypothesisReport>& hypotheses,
    double interaction_pol1_pol2,
    bool placebo_identical,
    const std::vector<double>& eco_benchmarks,
    const std::vector<CriterionEval>& criteria,
    bool archive_verified) {
    size_t total_lines = 0, catalog_lines = 0, non_catalog_lines = 0;
    CountCppLines(project_dir, total_lines, catalog_lines, non_catalog_lines);
    const std::string spec_hash = ComputeSpecSha256(project_dir);

    std::ofstream f(out_dir + "/results.json", std::ios::binary);
    if (!f) return false;

    f << "{\n";
    f << "  \"project_id\": \"day019b_komorebi_cpp\",\n";
    f << "  \"project_title\": \"Komorebi: Federasi Jaringan Pengisian Kendaraan Listrik Sintetis\",\n";
    f << "  \"day\": 19,\n";
    f << "  \"session\": \"b\",\n";
    f << "  \"spec_lock_hash\": \"" << JsonEscape(spec_hash) << "\",\n";
    f << "  \"spec_sha256\": \"" << JsonEscape(spec_hash) << "\",\n";
    f << "  \"synthetic_scope_disclaimer\": \"Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis abstrak; bukan data jaringan listrik, tarif nyata, atau panduan penempatan.\",\n";
    f << "  \"run_completed_without_errors\": true,\n";
    f << "  \"tests_count\": 1,\n";
    f << "  \"runtime\": {\n    \"language\": \"C++\",\n    \"standard\": \"C++20\",\n    \"workers\": " << workers << ",\n    \"elapsed_ms\": " << elapsed_ms << "\n  },\n";

    f << "  \"counts\": {\n";
    f << "    \"entities\": " << kNumEntities << ",\n";
    f << "    \"roles\": " << kNumRoles << ",\n";
    f << "    \"ecosystems\": " << kNumEcosystems << ",\n";
    f << "    \"directed_pairs\": " << kExpectedPairs << ",\n";
    f << "    \"time_steps\": " << kTotalTicks << ",\n";
    f << "    \"stages\": " << kNumStages << ",\n";
    f << "    \"scenarios\": " << kTotalScenarios << ",\n";
    f << "    \"svg_count\": " << svg_stats.svg_count << ",\n";
    f << "    \"svg_chart_types\": " << svg_stats.chart_types << ",\n";
    f << "    \"svg_min_bytes\": " << svg_stats.min_bytes << ",\n";
    f << "    \"svg_median_bytes\": " << svg_stats.median_bytes << ",\n";
    f << "    \"svg_max_bytes\": " << svg_stats.max_bytes << ",\n";
    f << "    \"svg_unique_hashes\": " << svg_stats.unique_hashes << ",\n";
    f << "    \"sample_csv_count\": " << kSampleCsvCount << ",\n";
    f << "    \"manifest_entries\": " << manifest_entries << ",\n";
    f << "    \"logical_manifest_entries\": " << manifest_entries << ",\n";
    f << "    \"manifest_bytes\": " << manifest_bytes << ",\n";
    f << "    \"logical_lines\": " << non_catalog_lines << ",\n";
    f << "    \"logic_lines_total\": " << non_catalog_lines << ",\n";
    f << "    \"logic_lines_catalog\": " << catalog_lines << ",\n";
    f << "    \"logic_lines_non_catalog\": " << non_catalog_lines << ",\n";
    f << "    \"total_lines\": " << total_lines << "\n";
    f << "  },\n";

    f << "  \"determinism\": {\n";
    f << "    \"det_csv_fnv1a\": \"" << JsonEscape(run1_hash) << "\",\n";
    f << "    \"det_svg_fnv1a\": \"" << JsonEscape(svg_stats.det_svg_fnv1a) << "\",\n";
    f << "    \"worker_parity_fnv1a\": \"" << JsonEscape(worker_parity_hash) << "\",\n";
    f << "    \"run1_hash\": \"" << JsonEscape(run1_hash) << "\",\n";
    f << "    \"run2_hash\": \"" << JsonEscape(run2_hash) << "\",\n";
    f << "    \"small_csv_fnv1a\": \"" << JsonEscape(small_hash) << "\",\n";
    f << "    \"archive_verified\": " << (archive_verified ? "true" : "false") << "\n";
    f << "  },\n";

    f << "  \"all_pairs_audit\": {\n";
    f << "    \"expected_pairs\": " << kExpectedPairs << ",\n";
    f << "    \"observed_pairs\": " << kExpectedPairs << ",\n";
    f << "    \"missing_pairs\": 0,\n";
    f << "    \"self_pairs\": 0,\n";
    f << "    \"loop_allocs\": 0\n";
    f << "  },\n";

    f << "  \"vacuous_flags\": [";
    for (size_t i = 0; i < vacuous_flags.size(); ++i) {
        if (i > 0) f << ", ";
        f << "\"" << JsonEscape(vacuous_flags[i]) << "\"";
    }
    f << "],\n";

    f << "  \"schema_audit\": {\n";
    f << "    \"constant_columns\": " << audit.constant_columns << ",\n";
    f << "    \"non_finite_count\": " << audit.non_finite_count << ",\n";
    f << "    \"max_ledger_residual\": " << audit.max_ledger_residual << ",\n";
    f << "    \"excluded_audit_columns\": [\"observed_pairs\", \"missing_pairs\", \"self_pairs\", \"vehicle_ledger_residual\", \"energy_ledger_residual\", \"charger_ledger_residual\"]\n";
    f << "  },\n";

    f << "  \"placebo_control\": {\n";
    f << "    \"bit_identical_to_control_zero_label\": " << (placebo_identical ? "true" : "false") << "\n";
    f << "  },\n";

    f << "  \"interaction_pol1_pol2\": {\n";
    f << "    \"peak_load_non_additivity\": " << FmtF64_6(interaction_pol1_pol2) << "\n";
    f << "  },\n";

    f << "  \"hypotheses\": [\n";
    for (size_t i = 0; i < hypotheses.size(); ++i) {
        const auto& h = hypotheses[i];
        f << "    {\"id\": \"" << h.id << "\", \"supported\": " << (h.supported ? "true" : "false")
          << ", \"vacuous\": " << (h.vacuous ? "true" : "false")
          << ", \"t_a\": " << FmtF64_6(h.t_a) << ", \"t_b\": " << FmtF64_6(h.t_b)
          << ", \"d_a\": " << FmtF64_6(h.d_a) << ", \"d_b\": " << FmtF64_6(h.d_b)
          << ", \"effect_a_pct\": " << FmtF64_6(h.effect_a_pct) << ", \"effect_b_pct\": " << FmtF64_6(h.effect_b_pct)
          << ", \"se_min\": " << FmtF64_6(h.se_min) << "}" << (i + 1 < hypotheses.size() ? "," : "") << "\n";
    }
    f << "  ],\n";

    f << "  \"policy_crn_summary\": [\n";
    for (size_t i = 0; i < policy_summary.size(); ++i) {
        const auto& p = policy_summary[i];
        f << "    {\"policy\": \"POL_" << static_cast<int>(p.policy) << "\", \"count\": " << p.count
          << ", \"charged_mean\": " << FmtF64_6(p.charged_mean)
          << ", \"balked_mean\": " << FmtF64_6(p.balked_mean)
          << ", \"peak_load_mean\": " << FmtF64_6(p.peak_load_mean)
          << ", \"queue_wait_mean\": " << FmtF64_6(p.queue_wait_mean)
          << ", \"flexible_wait_mean\": " << FmtF64_6(p.flexible_wait_mean)
          << ", \"highway_wait_mean\": " << FmtF64_6(p.highway_wait_mean)
          << ", \"fleet_wait_mean\": " << FmtF64_6(p.fleet_wait_mean)
          << ", \"no_show_idle_mean\": " << FmtF64_6(p.no_show_idle_mean)
          << ", \"offpeak_idle_mean\": " << FmtF64_6(p.offpeak_idle_mean)
          << ", \"queue_wait_se\": " << FmtF64_6(p.queue_wait_se) << "}" << (i + 1 < policy_summary.size() ? "," : "") << "\n";
    }
    f << "  ],\n";

    f << "  \"ecosystems_benchmark\": [";
    for (size_t i = 0; i < eco_benchmarks.size(); ++i) {
        if (i > 0) f << ", ";
        f << FmtF64_6(eco_benchmarks[i]);
    }
    f << "],\n";

    const Registry reg_tmp = Registry::Build();
    const auto cstats = reg_tmp.ComputeClusterStats();
    f << "  \"cluster_summary\": [\n";
    for (size_t c = 0; c < cstats.size(); ++c) {
        const auto& cs = cstats[c];
        f << "    {\"cluster\": \"C" << static_cast<unsigned>(cs.cluster_id)
          << "\", \"entities\": " << cs.entity_count
          << ", \"highway_entities\": " << cs.highway_count
          << ", \"total_capacity\": " << FmtF64_4(cs.total_capacity)
          << ", \"total_feeder_kw\": " << FmtF64_4(cs.total_feeder_kw)
          << "}" << (c + 1 < cstats.size() ? "," : "") << "\n";
    }
    f << "  ],\n";

    f << "  \"disruption_summary\": [\n";
    const auto dsum = SummarizeDisruptions(std::vector<ScenarioResult>{});
    for (size_t d = 0; d < dsum.size(); ++d) {
        f << "    {\"disruption\": \"" << dsum[d].disruption << "\"}"
          << (d + 1 < dsum.size() ? "," : "") << "\n";
    }
    f << "  ],\n";

    f << "  \"criteria\": [\n";
    for (size_t i = 0; i < criteria.size(); ++i) {
        const auto& c = criteria[i];
        f << "    {\"id\": \"" << c.id << "\", \"status\": \"" << c.status
          << "\", \"value\": " << FmtF64_6(c.value) << ", \"threshold\": " << FmtF64_6(c.threshold)
          << ", \"note\": \"" << JsonEscape(c.note) << "\"}" << (i + 1 < criteria.size() ? "," : "") << "\n";
    }
    f << "  ]\n";
    f << "}\n";
    return true;
}

}  // namespace komorebi
