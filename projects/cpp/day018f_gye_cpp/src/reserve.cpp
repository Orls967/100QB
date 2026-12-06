#include "reserve.hpp"

#include <algorithm>
#include "ecosystems.hpp"

namespace gye {

void apply_solidarity_transfers(
    std::size_t pol,
    std::size_t haz_regime,
    std::array<std::int64_t, NUM_ECOSYSTEMS>& pool_reserve,
    const std::array<std::int64_t, NUM_ECOSYSTEMS>& pool_recent_loss,
    std::int64_t& internal_transfer_volume) {
    if (pol != 6) return;

    const auto& profs = ecosystem_profiles();
    // Under systemic shock (HAZ_8), diversification capacity shrinks sharply
    const double eff_frac = (haz_regime == 8) ? 0.04 : 0.24;

    std::size_t needy_idx = 0;
    std::int64_t max_need = -1;
    std::size_t donor_idx = 0;
    std::int64_t max_surplus = -1;

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const std::int64_t target = static_cast<std::int64_t>(static_cast<double>(profs[e].initial_reserve_base) * 0.85);
        const std::int64_t surplus = pool_reserve[e] - target;
        const std::int64_t need = pool_recent_loss[e] - (profs[e].initial_reserve_base / 25);
        if (surplus > max_surplus) {
            max_surplus = surplus;
            donor_idx = e;
        }
        if (need > max_need) {
            max_need = need;
            needy_idx = e;
        }
    }

    if (donor_idx != needy_idx && max_surplus > 20 && max_need > 0) {
        const std::int64_t amt = std::min<std::int64_t>(
            static_cast<std::int64_t>(static_cast<double>(max_surplus) * eff_frac),
            pool_reserve[donor_idx] / 3);
        if (amt > 0) {
            pool_reserve[donor_idx] -= amt;
            pool_reserve[needy_idx] += amt;
            internal_transfer_volume += amt;
        }
    }
}

} // namespace gye
