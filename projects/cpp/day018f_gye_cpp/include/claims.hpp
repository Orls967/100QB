#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include "hazard.hpp"
#include "registry.hpp"
#include "rng.hpp"

namespace gye {

enum class PayoutRule : std::uint8_t {
    RULE_0_EqualPayout = 0,
    RULE_1_LossProportional = 1,
    RULE_2_NeedFirst = 2,
    RULE_3_ReserveProtect = 3,
    RULE_4_MutualSolidarity = 4,
    RULE_5_AdaptiveCoinsurance = 5
};

struct ClaimQueueState {
    std::array<std::int64_t, NUM_ECOSYSTEMS> open_claims{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> open_loss_fund{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> initial_open_claims{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> filed_claims{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> paid_claims{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> denied_claims{};
    std::array<std::int64_t, 64> payout_delay_hist{}; // 0..63 ticks
    std::int64_t total_claims_paid_fund = 0;
    std::int64_t total_basis_risk_gap = 0;
    std::int64_t total_delay_samples = 0;
};

// Core mechanism 3a (SIM-14): AdjudicateAndPayClaims
void AdjudicateAndPayClaims(
    std::size_t tick,
    std::size_t pol,
    std::size_t rule,
    std::size_t disruption,
    double cap_mult,
    const HazardState& hstate,
    const std::array<std::int64_t, NUM_ECOSYSTEMS>& insured_value,
    Rng& rng,
    ClaimQueueState& cstate,
    std::array<std::int64_t, NUM_ECOSYSTEMS>& pool_reserve,
    std::array<std::int64_t, NUM_ECOSYSTEMS>& pool_recent_loss,
    std::int64_t& total_reinsurance_received);

} // namespace gye
