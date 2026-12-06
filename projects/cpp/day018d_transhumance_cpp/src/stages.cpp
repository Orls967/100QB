#include "stages.hpp"

#include <cstdio>
#include <fstream>
#include <sstream>

#include "ecosystems.hpp"
#include "output.hpp"
#include "rng.hpp"

namespace transhumance {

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
    std::ostringstream summary;
    summary << "{\n"
            << "  \"project\": \"day018d_transhumance_cpp\",\n"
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

    for (std::size_t s = 0; s < NUM_STAGES; ++s) {
        char st_id[16];
        std::snprintf(st_id, sizeof(st_id), "S%03zu", s + 1);
        const std::size_t eco_id = s % NUM_ECOSYSTEMS;
        const std::size_t sc_idx =
            results.empty() ? 0 : (s * 589) % results.size();
        const double sc_conn =
            results.empty() ? stats.mean_habitat_connectivity
                            : results[sc_idx].habitat_connectivity_ratio;

        Fnv1a st_hash;
        st_hash.write_str(st_id);
        st_hash.write_str(reg.ecosystems[eco_id].name);

        for (std::size_t sub = 0; sub < STAGE_SUBENTRIES_PER_STAGE; ++sub) {
            const std::size_t ent_id = (s * 17 + sub * 7) % NUM_ENTITIES;
            const std::size_t role_id = (s * 11 + sub * 3) % NUM_ROLES;
            manifest << "{\"stage\":\"" << st_id
                     << "\",\"sub\":" << sub
                     << ",\"eco\":\"" << reg.ecosystems[eco_id].name
                     << "\",\"ent\":\"" << reg.entities[ent_id].code
                     << "\",\"role\":\"" << reg.roles[role_id].code
                     << "\"}\n";
            st_hash.write_str(reg.entities[ent_id].code);
        }

        summary << "    {\"stage\": \"" << st_id
                << "\", \"eco\": \"" << reg.ecosystems[eco_id].name
                << "\", \"subentries\": " << STAGE_SUBENTRIES_PER_STAGE
                << ", \"connectivity\": " << sc_conn
                << ", \"digest\": \"" << st_hash.hex() << "\"}";
        if (s + 1 < NUM_STAGES) {
            summary << ",";
        }
        summary << "\n";
    }

    summary << "  ]\n}\n";
    write_text_file(summary_json_path, summary.str());
    return sms;
}

} // namespace transhumance
