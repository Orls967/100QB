#pragma once

#include "model.hpp"
#include "stats.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace catasto {

struct SvgBatchStats {
    int svg_count = 0;
    int chart_types = 6;
    int unique_hashes = 0;
    int min_bytes = 0;
    int med_bytes = 0;
    int max_bytes = 0;
    uint64_t det_svg_fnv1a = 0;
};

SvgBatchStats generate_svg_suite(
    const std::string& svgs_dir,
    const std::vector<ScenarioResult>& results,
    const std::vector<PolicyCRNSummary>& pols,
    const std::vector<double>& eco_scores,
    int target_count);

}  // namespace catasto
