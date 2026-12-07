#pragma once

#include <cstddef>
#include <vector>

namespace clepsydra {

struct EcosystemBenchmark {
    std::size_t eco_id;
    const char* name;
    double demand_mult;
    double desal_mult;
    double reuse_mult;
    double energy_mult;
    double leakage_rate;
    double control_water_score;
    double control_energy_score;
    const char* primary_objective;
};

std::vector<EcosystemBenchmark> evaluate_ecosystem_benchmarks();
std::size_t verify_ecosystem_distinctness(const std::vector<EcosystemBenchmark>& profiles);

} // namespace clepsydra
