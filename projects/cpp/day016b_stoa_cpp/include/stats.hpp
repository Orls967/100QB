#pragma once

#include "registry.hpp"
#include "types.hpp"
#include <array>
#include <string>
#include <vector>

namespace stoa {

struct HypothesisResult {
    bool h1_pol1_phantom_pass = false;
    double h1_t = 0.0;
    double h1_se = 0.0;
    double h1_d = 0.0;

    bool h2_pol3_wear_pass = false;
    double h2_t = 0.0;
    double h2_se = 0.0;
    double h2_d = 0.0;

    bool h3_pol2_filled_pass = false;
    double h3_filled_t = 0.0;
    bool h3_pol2_wear_pass = false;
    double h3_wear_t = 0.0;
    double h3_se = 0.0;
    double h3_d = 0.0;

    bool placebo_pass = false;
    double placebo_t = 0.0;
    double placebo_se = 0.0;
    double placebo_d = 0.0;
};

struct EcoBenchmarkSummary {
    std::string eco_code;
    double mean_filled = 0.0;
    double mean_wait = 0.0;
    double mean_damage = 0.0;
    double benchmark_target = 0.0;
};

struct StatsReport {
    std::vector<PolicyCRNEntry> policy_crn;
    HypothesisResult hypotheses{};
    std::vector<std::string> vacuous_flags;
    int32_t constant_columns = 0;
    std::vector<EcoBenchmarkSummary> eco_benchmarks;
    int32_t distinct_ecosystems = 0;
};

StatsReport compute_stats_report(
    const Registry& reg,
    const std::vector<ScenarioMetrics>& rows);

} // namespace stoa
