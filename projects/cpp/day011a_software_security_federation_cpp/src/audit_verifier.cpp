#include "audit_verifier.hpp"
#include "svg.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace fed {

OutputAuditSummary audit_output_directory(
    const std::string& out_dir,
    const std::vector<EcoBenchmarkReport>& eco_reports) {

    OutputAuditSummary aud;
    if (!fs::exists(out_dir)) {
        aud.flags.push_back("MISSING_OUT_DIR");
        return aud;
    }

    for (const auto& entry : fs::recursive_directory_iterator(out_dir)) {
        if (!entry.is_regular_file()) continue;
        aud.total_files_on_disk += 1;
        auto rel = fs::relative(entry.path(), out_dir).generic_string();
        if (rel.rfind("figures/", 0) == 0 && entry.path().extension() == ".svg") {
            aud.svg_files_checked += 1;
            std::ifstream ifs(entry.path(), std::ios::binary);
            std::ostringstream ss;
            ss << ifs.rdbuf();
            std::string xml = ss.str();
            if (xml.size() > 15360) aud.oversized_svgs += 1;
            if (!validate_svg_xml(xml)) aud.bad_svg_xml += 1;
        } else if (rel.rfind("scenarios/", 0) == 0 && entry.path().extension() == ".csv") {
            aud.scenario_csvs_checked += 1;
        }
    }

    // Verify gallery links in atlas_index.html
    fs::path gal = fs::path(out_dir) / "atlas_index.html";
    if (fs::exists(gal)) {
        std::ifstream ifs(gal, std::ios::binary);
        std::ostringstream ss;
        ss << ifs.rdbuf();
        std::string html = ss.str();
        size_t pos = 0;
        while ((pos = html.find("src=\"", pos)) != std::string::npos) {
            pos += 5;
            size_t end = html.find('"', pos);
            if (end == std::string::npos) break;
            std::string link = html.substr(pos, end - pos);
            if (!fs::exists(fs::path(out_dir) / link)) {
                aud.broken_gallery_links += 1;
            }
            pos = end + 1;
        }
    } else {
        aud.flags.push_back("MISSING_GALLERY_HTML");
    }

    aud.all_ecos_non_constant = !eco_reports.empty();
    for (const auto& r : eco_reports) {
        if (!r.non_constant) {
            aud.all_ecos_non_constant = false;
            aud.flags.push_back("CONSTANT_ECO_BENCHMARK_" + r.code);
        }
    }

    if (aud.bad_svg_xml > 0) aud.flags.push_back("BAD_SVG_XML");
    if (aud.oversized_svgs > 0) aud.flags.push_back("OVERSIZED_SVG");
    if (aud.broken_gallery_links > 0) aud.flags.push_back("BROKEN_GALLERY_LINK");

    aud.passed = aud.flags.empty() && aud.all_ecos_non_constant;
    return aud;
}

} // namespace fed
