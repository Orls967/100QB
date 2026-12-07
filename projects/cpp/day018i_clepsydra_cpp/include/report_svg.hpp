#pragma once

#include "ecosystems.hpp"
#include "model.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace clepsydra {

inline constexpr std::size_t TARGET_SVG_COUNT = 6600;

struct SvgReportSummary {
    std::size_t count = 0;
    std::size_t chart_types = 6;
    std::size_t min_bytes = 0;
    std::size_t med_bytes = 0;
    std::size_t max_bytes = 0;
    std::size_t unique_hashes = 0;
    std::string det_svg_fnv1a;
};

SvgReportSummary generate_all_svgs(
    const std::string& out_dir,
    std::size_t target_count,
    std::size_t workers,
    const std::vector<ScenarioRow>& rows,
    const std::vector<EcosystemBenchmark>& eco_profiles);

} // namespace clepsydra
