#include "permits.hpp"
#include <algorithm>
#include <cmath>

namespace agora {

PermitTickOutcome IssueAndEnforcePermits(
    std::size_t tick,
    const ScenarioConfig& sc,
    std::array<int64_t, kNumClusters>& valid_permits,
    double enforcement_intensity,
    Xoshiro256Pp& rng
) {
    const CapacitySpec cap = GetCapacitySpec(sc.cap_level);
    int64_t issued_tot = 0;
    int64_t expired_tot = 0;
    int64_t revoked_tot = 0;
    int64_t exit_tot = 0;
    double compliance_acc = 0.0;
    double exclusion_acc = 0.0;
    double fee_rev = 0.0;

    const double base_fee = (sc.disruption == 5 && tick >= 210 && tick < 420) ? 14.5 : 10.0;
    const double fee_mult = (sc.policy == 4) ? 1.48 : ((sc.policy == 7) ? 0.92 : 1.0);

    for (std::size_t c = 0; c < kNumClusters; ++c) {
        int64_t iss = std::max<int64_t>(1, (cap.patrol_cap / 5) + ((tick + c) % 3 == 0 ? 1 : 0));
        if (sc.policy == 7) {
            iss += 1; // POL_7_AssociationSupport helps vendors obtain/renew permits
        }
        valid_permits[c] += iss;
        issued_tot += iss;

        // Weibull-inspired permit expiration
        const double wb = rng.SampleWeibull(2.1, 12.0);
        const double exp_rate = std::clamp(0.14 + 0.015 * (12.0 / std::max(4.0, wb)), 0.08, 0.32);
        int64_t exp_cnt = std::min(valid_permits[c], static_cast<int64_t>(std::round(static_cast<double>(valid_permits[c]) * exp_rate)));
        valid_permits[c] -= exp_cnt;
        expired_tot += exp_cnt;

        // Enforcement revocation & vendor exits
        double rev_prob = 0.04 + 0.14 * enforcement_intensity;
        if (sc.policy == 3) {
            rev_prob += 0.10; // POL_3_StrictEnforcement revokes more marginal permits
        }
        int64_t rev_cnt = std::min(valid_permits[c], static_cast<int64_t>(std::round(static_cast<double>(valid_permits[c]) * rev_prob)));
        valid_permits[c] -= rev_cnt;
        revoked_tot += rev_cnt;

        const int64_t exits = rev_cnt + ((sc.policy == 4 && rng.NextF64() < 0.25) ? 1 : 0);
        exit_tot += exits;

        double comp = 0.62 + 0.24 * enforcement_intensity + 0.06 * rng.NextF64();
        if (sc.policy == 3) {
            comp = std::min(0.98, comp + 0.14 + 0.04 * rng.NextF64());
        }
        if (sc.policy == 7 && c % 2 == 0) {
            comp = std::min(0.98, comp + 0.06);
        }
        compliance_acc += std::clamp(comp, 0.20, 0.99);

        double excl = 0.10 + 0.16 * (fee_mult - 1.0) + 0.10 * enforcement_intensity + 0.04 * rng.NextF64();
        if (sc.policy == 4) {
            excl += 0.12 + 0.04 * rng.NextF64(); // POL_4_DynamicFees excludes more small vendors
        }
        exclusion_acc += std::clamp(excl, 0.04, 0.75);

        fee_rev += static_cast<double>(valid_permits[c]) * base_fee * fee_mult;
    }

    return PermitTickOutcome{
        issued_tot,
        expired_tot,
        revoked_tot,
        compliance_acc / static_cast<double>(kNumClusters),
        exit_tot,
        exclusion_acc / static_cast<double>(kNumClusters),
        fee_rev,
    };
}

} // namespace agora
