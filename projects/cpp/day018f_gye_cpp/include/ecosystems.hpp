#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include "registry.hpp"

namespace gye {

struct EcosystemProfile {
    std::size_t id = 0;
    const char* name = nullptr;
    const char* category = nullptr;
    const char* objective = nullptr;
    const char* key_metric = nullptr;
    double base_hazard_rate = 0.0;
    double loss_severity_mu = 0.0;
    double loss_severity_sigma = 0.0;
    double base_premium_rate = 0.0;
    double admin_cost_rate = 0.0;
    double exit_elasticity = 0.0;
    double index_basis_error = 0.0;
    std::int64_t initial_reserve_base = 0;
    std::int64_t initial_insured_base = 0;
    std::size_t adjudication_cap = 0;
};

const std::array<EcosystemProfile, NUM_ECOSYSTEMS>& ecosystem_profiles();

struct EcosystemBenchmark {
    std::size_t eco_id = 0;
    std::int64_t ctrl_claims_paid = 0;
    std::int64_t ctrl_final_reserve = 0;
    std::int64_t ctrl_member_exit = 0;
    double ctrl_solvency_ratio = 0.0;
};

std::array<EcosystemBenchmark, NUM_ECOSYSTEMS> compute_ecosystem_benchmarks();

} // namespace gye
