#pragma once
#include "config.hpp"
#include "model.hpp"
#include <string>
#include <vector>

namespace fed {

struct SyntheticAdvisoryRecord {
    std::string cve_synth_id;
    int vuln_class;
    int impact_level;
    int disc_policy;
    int publish_step;
    int patch_step;
    std::string severity_label;
    std::string affected_ecosystems;
    double confidence_score;
};

std::vector<SyntheticAdvisoryRecord> generate_advisory_feed(
    const std::vector<ScenarioResult>& sample_results);

std::string format_advisory_feed_csv(
    const std::vector<SyntheticAdvisoryRecord>& feed);

} // namespace fed
