#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include "registry.hpp"

namespace gye {

struct ReserveLedger {
    std::int64_t initial_reserve_fund_unit = 0;
    std::int64_t premium_collected_fund_unit = 0;
    std::int64_t reinsurance_received_fund_unit = 0;
    std::int64_t claims_paid_fund_unit = 0;
    std::int64_t admin_cost_fund_unit = 0;
    std::int64_t reinsurance_premium_paid_fund_unit = 0;
    std::int64_t final_reserve_fund_unit = 0;

    std::int64_t residual() const noexcept {
        const std::int64_t lhs = initial_reserve_fund_unit + premium_collected_fund_unit + reinsurance_received_fund_unit;
        const std::int64_t rhs = claims_paid_fund_unit + admin_cost_fund_unit + reinsurance_premium_paid_fund_unit + final_reserve_fund_unit;
        return lhs - rhs;
    }
};

struct ClaimsLedger {
    std::int64_t initial_open_claim_unit = 0;
    std::int64_t filed_claim_unit = 0;
    std::int64_t paid_claim_unit = 0;
    std::int64_t denied_claim_unit = 0;
    std::int64_t final_open_claim_unit = 0;

    std::int64_t residual() const noexcept {
        return (initial_open_claim_unit + filed_claim_unit) - (paid_claim_unit + denied_claim_unit + final_open_claim_unit);
    }
};

struct InsuredLedger {
    std::int64_t initial_insured_value_unit = 0;
    std::int64_t enrolled_value_unit = 0;
    std::int64_t withdrawn_value_unit = 0;
    std::int64_t expired_value_unit = 0;
    std::int64_t final_insured_value_unit = 0;

    std::int64_t residual() const noexcept {
        return (initial_insured_value_unit + enrolled_value_unit) - (withdrawn_value_unit + expired_value_unit + final_insured_value_unit);
    }
};

// Internal zero-sum solidarity transfer across pools (POL_6 / RULE_4).
void apply_solidarity_transfers(
    std::size_t pol,
    std::size_t haz_regime,
    std::array<std::int64_t, NUM_ECOSYSTEMS>& pool_reserve,
    const std::array<std::int64_t, NUM_ECOSYSTEMS>& pool_recent_loss,
    std::int64_t& internal_transfer_volume);

} // namespace gye
