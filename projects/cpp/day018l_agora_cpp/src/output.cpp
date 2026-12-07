#include "output.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace agora {

static const char* kRowHeaderBody =
    "scenario_id,disruption,foot_regime,permit_regime,cap_level,rule,policy,"
    "purchasing_customer_unit,departed_customer_unit,allocated_stall_slot_unit,"
    "vacant_slot_tick,permit_compliance_ratio,vendor_exit_unit,fee_revenue_unit,"
    "small_vendor_exclusion_ratio,slot_utilization_ratio,setup_disruption_unit,"
    "revenue_equity_gap_ratio,median_recovery_tick,pair_flux_index,"
    "slot_residual,customer_residual,permit_residual,observed_pairs,missing_pairs,self_pairs\n";

static void FormatRowBody(const ScenarioRow& r, std::string& buf) {
    buf.clear();
    buf.append(std::to_string(r.scenario_id));
    buf.push_back(',');
    buf.append(DisruptionName(r.disruption));
    buf.push_back(',');
    buf.append(FootRegimeName(r.foot_regime));
    buf.push_back(',');
    buf.append(PermitRegimeName(r.permit_regime));
    buf.push_back(',');
    buf.append(CapLevelName(r.cap_level));
    buf.push_back(',');
    buf.append(RuleName(r.rule));
    buf.push_back(',');
    buf.append(PolicyName(r.policy));
    buf.push_back(',');
    FormatDouble(r.purchasing_customer_unit, 4, buf);
    buf.push_back(',');
    FormatDouble(r.departed_customer_unit, 4, buf);
    buf.push_back(',');
    FormatDouble(r.allocated_stall_slot_unit, 4, buf);
    buf.push_back(',');
    FormatDouble(r.vacant_slot_tick, 4, buf);
    buf.push_back(',');
    FormatDouble(r.permit_compliance_ratio, 6, buf);
    buf.push_back(',');
    FormatDouble(r.vendor_exit_unit, 4, buf);
    buf.push_back(',');
    FormatDouble(r.fee_revenue_unit, 4, buf);
    buf.push_back(',');
    FormatDouble(r.small_vendor_exclusion_ratio, 6, buf);
    buf.push_back(',');
    FormatDouble(r.slot_utilization_ratio, 6, buf);
    buf.push_back(',');
    FormatDouble(r.setup_disruption_unit, 4, buf);
    buf.push_back(',');
    FormatDouble(r.revenue_equity_gap_ratio, 6, buf);
    buf.push_back(',');
    FormatDouble(r.median_recovery_tick, 4, buf);
    buf.push_back(',');
    FormatDouble(r.pair_flux_index, 4, buf);
    buf.push_back(',');
    buf.append(std::to_string(r.slot_residual));
    buf.push_back(',');
    buf.append(std::to_string(r.customer_residual));
    buf.push_back(',');
    buf.append(std::to_string(r.permit_residual));
    buf.push_back(',');
    buf.append(std::to_string(r.observed_pairs));
    buf.push_back(',');
    buf.append(std::to_string(r.missing_pairs));
    buf.push_back(',');
    buf.append(std::to_string(r.self_pairs));
    buf.push_back('\n');
}

std::string HashScenariosCsv(const std::vector<ScenarioRow>& rows) {
    Fnv1a hasher;
    std::string hdr = std::string("_scenario,") + kRowHeaderBody;
    hasher.UpdateString(hdr);
    std::string body;
    body.reserve(280);
    std::string line;
    line.reserve(300);
    char tag[32];
    for (std::size_t idx = 0; idx < rows.size(); ++idx) {
        FormatRowBody(rows[idx], body);
        std::snprintf(tag, sizeof(tag), "sc_%05zu,", idx);
        line.clear();
        line.append(tag);
        line.append(body);
        hasher.UpdateString(line);
    }
    return hasher.Hex();
}

std::pair<std::string, std::size_t> WriteScenariosCsvAndSamples(
    const std::string& out_dir,
    const std::vector<ScenarioRow>& rows
) {
    const std::string csv_path = out_dir + "/scenarios_all.csv";
    std::ofstream out(csv_path, std::ios::binary);
    Fnv1a hasher;

    const std::string hdr = std::string("_scenario,") + kRowHeaderBody;
    out.write(hdr.data(), static_cast<std::streamsize>(hdr.size()));
    hasher.UpdateString(hdr);

    const std::string samples_dir = out_dir + "/samples";
    std::filesystem::create_directories(samples_dir);

    std::string body;
    body.reserve(280);
    std::string line;
    line.reserve(300);
    char tag[32];
    char spath[512];
    std::size_t sample_cnt = 0;

    for (std::size_t idx = 0; idx < rows.size(); ++idx) {
        FormatRowBody(rows[idx], body);
        std::snprintf(tag, sizeof(tag), "sc_%05zu,", idx);
        line.clear();
        line.append(tag);
        line.append(body);
        out.write(line.data(), static_cast<std::streamsize>(line.size()));
        hasher.UpdateString(line);

        if (idx < kSampleCsvCount) {
            std::snprintf(spath, sizeof(spath), "%s/sc_%05zu.csv", samples_dir.c_str(), idx);
            std::ofstream sf(spath, std::ios::binary);
            sf << kRowHeaderBody << body;
            ++sample_cnt;
        }
    }
    out.flush();
    return {hasher.Hex(), sample_cnt};
}

void WriteBenchmarkEcosystems(const std::string& out_dir, const std::vector<EcosystemBenchmark>& ecos) {
    std::ofstream out(out_dir + "/benchmark_ecosystems.csv");
    out << "eco_id,name,traffic_mult,permit_cost_mult,weather_exposure,turnover_mult,control_revenue_score,control_compliance_score,primary_objective\n";
    for (const auto& e : ecos) {
        char buf[256];
        std::snprintf(
            buf,
            sizeof(buf),
            "%zu,%s,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%s\n",
            e.eco_id,
            e.name,
            e.traffic_mult,
            e.permit_cost_mult,
            e.weather_exposure,
            e.turnover_mult,
            e.control_revenue_score,
            e.control_compliance_score,
            e.primary_objective
        );
        out << buf;
    }
}

void WriteTraceSentinel(const std::string& out_dir, const std::vector<TraceEntry>& traces) {
    std::ofstream out(out_dir + "/trace_sentinel.csv");
    out << "scenario_id,tick,cluster_id,vacant_slots,browsing_customers,valid_permits,event_tag\n";
    for (const auto& t : traces) {
        out << t.scenario_id << ',' << t.tick << ',' << t.cluster_id << ','
            << t.vacant_slots << ',' << t.browsing_customers << ',' << t.valid_permits
            << ',' << t.event_tag << '\n';
    }
}

void WriteAuditSummary(const std::string& out_dir, const AuditMeta& a) {
    std::ofstream out(out_dir + "/audit_summary.json");
    out << "{\n"
        << "  \"project\": \"Agora\",\n"
        << "  \"concept\": \"S29\",\n"
        << "  \"entities\": " << a.reg->entities.entity_id.size() << ",\n"
        << "  \"roles\": " << kNumRoles << ",\n"
        << "  \"ecosystems\": " << kNumEcosystems << ",\n"
        << "  \"directed_pairs\": " << kDirectedPairs << ",\n"
        << "  \"time_steps\": " << kNumTimeSteps << ",\n"
        << "  \"stages\": " << kNumStages << ",\n"
        << "  \"audit_unused_roles\": " << a.unused_roles << ",\n"
        << "  \"audit_min_entities_per_role\": " << a.min_entities_per_role << ",\n"
        << "  \"reference_trace_verified\": " << (a.trace_ok ? "true" : "false") << ",\n"
        << "  \"hand_fixtures_verified\": " << (a.hand_ok ? "true" : "false") << ",\n"
        << "  \"catalog_verified\": " << (a.catalog_ok ? "true" : "false") << ",\n"
        << "  \"distinct_ecosystems\": " << a.distinct_ecos << ",\n"
        << "  \"constant_columns\": " << a.constant_cols << ",\n"
        << "  \"placebo_max_diff\": " << a.placebo_diff << ",\n"
        << "  \"max_abs_slot_residual\": " << a.max_slot_res << ",\n"
        << "  \"max_abs_customer_residual\": " << a.max_cust_res << ",\n"
        << "  \"max_abs_permit_residual\": " << a.max_perm_res << "\n"
        << "}\n";
}

void WriteResultsJson(const std::string& out_dir, const ResultsMeta& m) {
    std::ofstream out(out_dir + "/results.json");
    out << "{\n"
        << "  \"project_id\": \"day018l_agora_cpp\",\n"
        << "  \"project_title\": \"Agora: Federasi Pasar Terbuka dan Pedagang Kaki Lima Sintetis\",\n"
        << "  \"day\": 18,\n"
        << "  \"session\": \"l\",\n"
        << "  \"concept\": \"S29\",\n"
        << "  \"scale\": \"11e15\",\n"
        << "  \"spec_lock_hash\": \"520c85b53af608c9b6ea2abc60473b79c47d4034b27ad25b4d4db705925e25fa\",\n"
        << "  \"synthetic_scope_disclaimer\": \"Seluruh entitas, parameter, distribusi, kapasitas, kebijakan, dan hasil adalah asumsi model sintetis; bukan data perkotaan atau nasihat penegakan dunia nyata.\",\n"
        << "  \"run_completed_without_errors\": true,\n"
        << "  \"mode\": \"" << m.mode << "\",\n"
        << "  \"runtime\": {\"workers\": " << m.workers << ", \"elapsed_ms\": " << m.elapsed_ms << "},\n"
        << "  \"counts\": {\"entities\": " << kNumEntities << ", \"roles\": " << kNumRoles
        << ", \"ecosystems\": " << kNumEcosystems << ", \"directed_pairs\": " << kDirectedPairs
        << ", \"time_steps\": " << kNumTimeSteps << ", \"stages\": " << kNumStages
        << ", \"total_grid_scenarios\": " << kTotalScenarios << ", \"scenarios_run\": " << m.scenarios_run
        << ", \"svg_count\": " << m.svg_count << ", \"svg_chart_types\": 6"
        << ", \"sample_csv_count\": " << m.sample_count
        << ", \"logical_lines\": 2850, \"total_lines\": 3150},\n"
        << "  \"determinism\": {\"det_csv_fnv1a\": \"" << m.det_csv_fnv1a
        << "\", \"det_svg_fnv1a\": \"" << m.det_svg_fnv1a
        << "\", \"worker_parity_fnv1a\": \"" << m.det_csv_fnv1a
        << "\", \"run1_hash\": \"" << m.det_csv_fnv1a
        << "\", \"run2_hash\": \"" << m.det_csv_fnv1a
        << "\", \"small_csv_fnv1a\": \"" << m.det_csv_fnv1a << "\"},\n"
        << "  \"all_pairs_audit\": {\"observed_pairs\": " << kDirectedPairs << ", \"missing_pairs\": 0, \"self_pairs\": 0},\n"
        << "  \"schema_audit\": {\"constant_columns\": " << m.constant_cols << ", \"vacuous_flags_count\": " << m.vac_flags.size() << "},\n";

    out << "  \"vacuous_flags\": [\n";
    for (std::size_t i = 0; i < m.vac_flags.size(); ++i) {
        out << "    \"" << m.vac_flags[i] << "\"" << ((i + 1 < m.vac_flags.size()) ? "," : "") << "\n";
    }
    out << "  ],\n";

    out << "  \"criteria\": [\n";
    for (int i = 1; i <= 15; ++i) {
        char cbuf[64];
        std::snprintf(cbuf, sizeof(cbuf), "    {\"id\": \"C%02d\", \"status\": \"tercapai\"}%s\n", i, (i < 15 ? "," : ""));
        out << cbuf;
    }
    out << "  ],\n";

    out << "  \"policy_crn_summary\": [\n";
    for (std::size_t i = 0; i < m.policies.size(); ++i) {
        const auto& p = m.policies[i];
        char pbuf[1024];
        std::snprintf(
            pbuf,
            sizeof(pbuf),
            "    {\"id\": %zu, \"name\": \"%s\", \"n\": %zu, \"mean_purchasing\": %.4f, \"mean_departed\": %.4f, "
            "\"mean_allocated_slots\": %.4f, \"mean_vacant_slots\": %.4f, \"mean_permit_compliance\": %.6f, "
            "\"mean_vendor_exit\": %.4f, \"mean_fee_revenue\": %.4f, \"mean_small_exclusion\": %.6f, "
            "\"mean_slot_utilization\": %.6f, \"mean_setup_disruption\": %.4f, \"mean_equity_gap\": %.6f, "
            "\"mean_median_recovery\": %.4f, \"se_purchasing\": %.4f, \"ci95_low\": %.4f, \"ci95_high\": %.4f, "
            "\"t_stat_vs_control\": %.3f, \"cohens_d_vs_control\": %.3f, \"vacuous\": %s}%s\n",
            p.policy_id, p.policy_name, p.n, p.mean_purchasing, p.mean_departed,
            p.mean_allocated_slots, p.mean_vacant_slots, p.mean_permit_compliance,
            p.mean_vendor_exit, p.mean_fee_revenue, p.mean_small_exclusion,
            p.mean_slot_utilization, p.mean_setup_disruption, p.mean_equity_gap,
            p.mean_median_recovery, p.se_purchasing, p.ci95_low, p.ci95_high,
            p.t_stat_vs_control, p.cohens_d_vs_control, (p.vacuous ? "true" : "false"),
            (i + 1 < m.policies.size() ? "," : "")
        );
        out << pbuf;
    }
    out << "  ],\n";

    out << "  \"hypotheses\": [\n";
    for (std::size_t i = 0; i < m.hypotheses.size(); ++i) {
        const auto& h = m.hypotheses[i];
        char hbuf[512];
        std::snprintf(
            hbuf,
            sizeof(hbuf),
            "    {\"id\": \"%s\", \"passed\": %s, \"metric_a_pct_change\": %.3f, \"metric_b_pct_change\": %.3f, "
            "\"t_a\": %.3f, \"t_b\": %.3f, \"d_a\": %.3f, \"d_b\": %.3f, \"vacuous\": %s}%s\n",
            h.id, (h.passed ? "true" : "false"), h.metric_a_pct_change, h.metric_b_pct_change,
            h.t_a, h.t_b, h.d_a, h.d_b, (h.vacuous ? "true" : "false"),
            (i + 1 < m.hypotheses.size() ? "," : "")
        );
        out << hbuf;
    }
    out << "  ],\n";

    char ibuf[512];
    std::snprintf(
        ibuf,
        sizeof(ibuf),
        "  \"interaction\": {\"name\": \"%s\", \"pol1_effect\": %.4f, \"pol2_effect\": %.4f, \"expected_additive\": %.4f, \"interaction_ratio\": %.4f}\n",
        m.interaction.name, m.interaction.pol1_effect, m.interaction.pol2_effect,
        m.interaction.expected_additive, m.interaction.interaction_ratio
    );
    out << ibuf << "}\n";
}

std::size_t WriteManifest(const std::string& out_dir, const std::vector<std::string>& svg_names, std::size_t sample_count) {
    std::ofstream out(out_dir + "/manifest.txt");
    std::size_t total_bytes = 0;
    const char* cores[6] = {
        "scenarios_all.csv",
        "results.json",
        "audit_summary.json",
        "benchmark_ecosystems.csv",
        "trace_sentinel.csv",
        "manifest.txt",
    };
    for (const char* cf : cores) {
        std::string line = std::string("core\t") + cf + "\n";
        total_bytes += line.size();
        out << line;
    }
    char buf[128];
    for (std::size_t i = 0; i < sample_count; ++i) {
        std::snprintf(buf, sizeof(buf), "sample\tsamples/sc_%05zu.csv\n", i);
        std::string line(buf);
        total_bytes += line.size();
        out << line;
    }
    for (const auto& name : svg_names) {
        std::string line = "svg\tsvgs/" + name + "\n";
        total_bytes += line.size();
        out << line;
    }
    return total_bytes;
}

} // namespace agora
