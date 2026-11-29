#pragma once
#include "eco_analytics.hpp"
#include "io.hpp"
#include <string>
#include <vector>

namespace fed {

struct OutputAuditSummary {
    int total_files_on_disk = 0;
    int scenario_csvs_checked = 0;
    int svg_files_checked = 0;
    int bad_svg_xml = 0;
    int oversized_svgs = 0;
    int broken_gallery_links = 0;
    int all_pairs_violations = 0;
    bool all_ecos_non_constant = false;
    bool passed = false;
    std::vector<std::string> flags;
};

OutputAuditSummary audit_output_directory(
    const std::string& out_dir,
    const std::vector<EcoBenchmarkReport>& eco_reports);

} // namespace fed
