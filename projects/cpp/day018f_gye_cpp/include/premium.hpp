#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include "registry.hpp"
#include "rng.hpp"

namespace gye {

enum class MembershipRegime : std::uint8_t {
    MEMB_0_Stable = 0,
    MEMB_1_GradualRateExit = 1,
    MEMB_2_StrongAdverseSelection = 2,
    MEMB_3_SeasonalEntry = 3,
    MEMB_4_ClusterCorrelatedExit = 4
};

struct PremiumState {
    std::array<std::int64_t, NUM_ECOSYSTEMS> insured_value{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> initial_insured_value{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> enrolled_value{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> withdrawn_value{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> expired_value{};
    std::array<double, NUM_ECOSYSTEMS> low_risk_share{};
    std::int64_t total_premium_collected = 0;
    std::int64_t total_admin_cost = 0;
    std::int64_t total_reinsurance_premium = 0;
    std::int64_t total_member_exit_unit = 0;
};

// Core mechanism 1 (SIM-14): CollectPremiumsAndPoolReserve
void CollectPremiumsAndPoolReserve(
    std::size_t tick,
    std::size_t pol,
    std::size_t memb_regime,
    std::size_t disruption,
    double cap_mult,
    double subsidy_factor,
    Rng& rng,
    PremiumState& pstate,
    std::array<std::int64_t, NUM_ECOSYSTEMS>& pool_reserve,
    std::array<std::int64_t, NUM_ECOSYSTEMS>& pool_recent_loss);

} // namespace gye
