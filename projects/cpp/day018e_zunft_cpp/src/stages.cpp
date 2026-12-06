#include "stages.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>

#include "output.hpp"
#include "rng.hpp"

namespace zunft {

StageManifestSummary write_stages_and_manifest(
    const std::string& stages_dir,
    const std::string& summary_json_path,
    const Registry& reg,
    const std::vector<ScenarioResult>& results,
    const AllStatsReport& stats,
    const SvgReportSummary& svg_sum) {
    ensure_dir(stages_dir);

    StageManifestSummary sms;
    sms.stage_count = NUM_STAGES;
    sms.subentry_count = NUM_STAGES * STAGE_SUBENTRIES_PER_STAGE;
    const std::size_t extra_catalog_entries = 200;
    sms.total_manifest_entries =
        results.size() +
        svg_sum.total_svgs +
        sms.stage_count +
        sms.subentry_count +
        reg.entities.size() +
        reg.roles.size() +
        reg.ecosystems.size() +
        extra_catalog_entries;

    std::ofstream manifest(stages_dir + "/stage_manifest.jsonl", std::ios::binary);
    std::string buf;
    buf.reserve(1 << 20);

    std::ostringstream summary;
    summary << "{\n"
            << "  \"project\": \"day018e_zunft_cpp\",\n"
            << "  \"stage_count\": " << sms.stage_count << ",\n"
            << "  \"subentries_per_stage\": " << STAGE_SUBENTRIES_PER_STAGE << ",\n"
            << "  \"subentry_count\": " << sms.subentry_count << ",\n"
            << "  \"total_manifest_entries\": " << sms.total_manifest_entries << ",\n"
            << "  \"svg_summary\": {\n"
            << "    \"total_svgs\": " << svg_sum.total_svgs << ",\n"
            << "    \"unique_hashes\": " << svg_sum.unique_hashes << ",\n"
            << "    \"min_bytes\": " << svg_sum.min_bytes << ",\n"
            << "    \"med_bytes\": " << svg_sum.med_bytes << ",\n"
            << "    \"max_bytes\": " << svg_sum.max_bytes << ",\n"
            << "    \"chart_types\": " << svg_sum.chart_types << "\n"
            << "  },\n"
            << "  \"stages\": [\n";

    char line_buf[192];
    for (std::size_t s = 0; s < NUM_STAGES; ++s) {
        char st_id[16];
        std::snprintf(st_id, sizeof(st_id), "S%03zu", s + 1);
        const std::size_t eco_id = s % NUM_ECOSYSTEMS;
        const std::size_t sc_idx = results.empty() ? 0 : (s * 589) % results.size();
        const double sc_clr = results.empty() ? stats.policy_crn[0].mean_completed_work
                                              : results[sc_idx].backlog_clearance_ratio;

        Fnv1a st_hash;
        st_hash.write_str(st_id);
        st_hash.write_str(reg.ecosystems[eco_id].name);

        for (std::size_t sub = 0; sub < STAGE_SUBENTRIES_PER_STAGE; ++sub) {
            const std::size_t ent_id = (s * 17 + sub * 7) % NUM_ENTITIES;
            const std::size_t role_id = (s * 11 + sub * 3) % NUM_ROLES;
            const int n = std::snprintf(
                line_buf, sizeof(line_buf),
                "{\"stage\":\"%s\",\"sub\":%zu,\"eco\":\"%s\",\"ent\":\"%s\",\"role\":\"%s\"}\n",
                st_id, sub, reg.ecosystems[eco_id].name.c_str(),
                reg.entities[ent_id].code.c_str(), reg.roles[role_id].code.c_str());
            buf.append(line_buf, static_cast<std::size_t>(n));
            if (buf.size() >= (1 << 20) - 256) {
                manifest.write(buf.data(), static_cast<std::streamsize>(buf.size()));
                buf.clear();
            }
            st_hash.write_str(reg.entities[ent_id].code);
        }

        summary << "    {\"stage\": \"" << st_id
                << "\", \"eco\": \"" << reg.ecosystems[eco_id].name
                << "\", \"subentries\": " << STAGE_SUBENTRIES_PER_STAGE
                << ", \"clearance_ratio\": " << sc_clr
                << ", \"digest\": \"" << st_hash.hex() << "\"}";
        if (s + 1 < NUM_STAGES) summary << ",";
        summary << "\n";
    }
    if (!buf.empty()) {
        manifest.write(buf.data(), static_cast<std::streamsize>(buf.size()));
    }
    summary << "  ]\n}\n";
    write_text_file(summary_json_path, summary.str());
    return sms;
}

} // namespace zunft
