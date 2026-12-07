#pragma once
#include "registry.hpp"
#include "rng.hpp"
#include "scenarios.hpp"
#include <array>
#include <cstdint>

namespace agora {

struct PermitTickOutcome {
    int64_t issued_permits;
    int64_t expired_permits;
    int64_t revoked_permits;
    double compliance_ratio;
    int64_t vendor_exits;
    double small_vendor_exclusion;
    double fee_revenue;
};

PermitTickOutcome IssueAndEnforcePermits(
    std::size_t tick,
    const ScenarioConfig& sc,
    std::array<int64_t, kNumClusters>& valid_permits,
    double enforcement_intensity,
    Xoshiro256Pp& rng
);

} // namespace agora
