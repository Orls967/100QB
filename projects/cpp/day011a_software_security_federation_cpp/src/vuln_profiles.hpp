#pragma once
#include "config.hpp"
#include "model.hpp"
#include <array>
#include <string>
#include <vector>

namespace fed {

struct VulnVectorProfile {
    int vuln_class;
    std::string code;
    int64_t attack_complexity_fp;
    int64_t privileges_required_fp;
    int64_t scope_change_fp;
    int64_t confidentiality_impact_fp;
    int64_t integrity_impact_fp;
    int64_t availability_impact_fp;
    std::array<int64_t, NUM_ECOSYSTEMS> eco_susceptibility_fp{};
};

struct VulnClassBenchmark {
    int vuln_class;
    std::string code;
    int count = 0;
    double mean_exposure = 0.0;
    double mean_disclosure = 0.0;
    double mean_patch_avail = 0.0;
    double mean_affected = 0.0;
    double mean_trans_vuln = 0.0;
    double mean_downtime = 0.0;
    double mean_cost = 0.0;
};

const std::array<VulnVectorProfile, NUM_VULN_CLASSES>& vuln_vector_profiles();

std::vector<VulnClassBenchmark> summarize_vuln_classes(
    const std::vector<ScenarioResult>& results);

std::string format_vuln_class_benchmarks_csv(
    const std::vector<VulnClassBenchmark>& rows);

int64_t compute_effective_exploit_pressure(
    int vuln_class,
    int impact_level,
    int ecosystem_id,
    int step,
    int detect_step);

} // namespace fed
