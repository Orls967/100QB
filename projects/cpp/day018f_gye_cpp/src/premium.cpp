#include "premium.hpp"

#include <algorithm>
#include <cmath>
#include "catalogs.hpp"
#include "ecosystems.hpp"

namespace gye {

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
    std::array<std::int64_t, NUM_ECOSYSTEMS>& pool_recent_loss) {
    const auto& profs = ecosystem_profiles();
    const auto& treaties = pool_treaty_catalog_a();
    const auto& ret_cat = member_retention_catalog_a();

    const bool price_crash = (disruption == 4 && tick >= 210 && tick < 420);
    const bool member_exit_wave = ((disruption == 5 || disruption == 9) && tick >= 150 && tick < 360);
    const bool subsidy_cut = (disruption == 8 && tick >= 210 && tick < 420);
    const double eff_subsidy = subsidy_cut ? (subsidy_factor * 0.30) : subsidy_factor;

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const auto& ep = profs[e];
        const auto& tr = treaties[e * NUM_FAMILIES + (e % NUM_FAMILIES)];
        const auto& mr = ret_cat[e * NUM_FAMILIES + (e % NUM_FAMILIES)];

        // Seasonal enrollment at start of each 210-tick season
        std::int64_t enroll = 0;
        if (tick % TICKS_PER_SEASON == 0 && tick > 0) {
            const double enroll_mult = (memb_regime == 3) ? 1.45 : 1.00;
            const double u = 0.85 + 0.30 * rng.uniform01();
            enroll = static_cast<std::int64_t>(
                static_cast<double>(pstate.initial_insured_value[e]) * mr.seasonal_enroll_rate * enroll_mult * u);
        } else if (memb_regime == 3 && (tick % TICKS_PER_SEASON == 15)) {
            enroll = static_cast<std::int64_t>(static_cast<double>(pstate.initial_insured_value[e]) * 0.015);
        }

        // Price crash reduces active insured value via expiration/revaluation
        std::int64_t expire = 0;
        if (price_crash && (tick % 30 == 0)) {
            expire = static_cast<std::int64_t>(static_cast<double>(pstate.insured_value[e]) * 0.038);
        } else if (tick % TICKS_PER_SEASON == 209) {
            expire = static_cast<std::int64_t>(static_cast<double>(pstate.insured_value[e]) * 0.045);
        }

        // Premium rate calculation
        double rate = ep.base_premium_rate * (0.90 + 0.15 * tr.tariff_load);
        if (pol == 1) {
            // Risk-based premium: higher for high-risk pools, lower for low-risk
            rate *= (1.30 - 0.55 * pstate.low_risk_share[e]);
        } else if (pol == 5) {
            // Reserve buffer surcharge when pool reserve is below target
            const double target = static_cast<double>(ep.initial_reserve_base) * cap_mult * 1.35;
            if (static_cast<double>(pool_reserve[e]) < target) {
                rate *= 1.18;
            }
        } else if (pol == 7) {
            rate *= (1.0 - 0.30 * eff_subsidy);
        }

        // Collect premium every 10 ticks (or every tick scaled by 0.1)
        const double raw_prem = static_cast<double>(pstate.insured_value[e]) * rate * 0.10;
        const std::int64_t prem = std::max<std::int64_t>(0, static_cast<std::int64_t>(raw_prem + 0.5));
        pool_reserve[e] += prem;
        pstate.total_premium_collected += prem;

        // Admin cost (POL_3 / POL_8 index payout reduces admin cost by 30%)
        double adm_frac = ep.admin_cost_rate * (0.85 + 0.25 * tr.admin_overhead);
        if (pol == 3 || pol == 8) {
            adm_frac *= 0.70;
        }
        std::int64_t adm = std::max<std::int64_t>(1, static_cast<std::int64_t>(static_cast<double>(prem) * adm_frac));
        if (adm > pool_reserve[e]) adm = pool_reserve[e];
        pool_reserve[e] -= adm;
        pstate.total_admin_cost += adm;

        // Reinsurance premium (POL_2 / POL_8 active stop-loss, baseline minimal treaty)
        double reins_frac = 0.06;
        if (pol == 2) {
            reins_frac = 0.09 * (0.85 + 0.25 * tr.reins_rate_on_line);
        } else if (pol == 8) {
            reins_frac = 0.08 * (0.85 + 0.25 * tr.reins_rate_on_line);
        }
        std::int64_t reins_p = std::max<std::int64_t>(1, static_cast<std::int64_t>(static_cast<double>(prem) * reins_frac + 0.5));
        if (reins_p > pool_reserve[e]) reins_p = pool_reserve[e];
        pool_reserve[e] -= reins_p;
        pstate.total_reinsurance_premium += reins_p;

        // Member exit via Beta distribution (MEMB_0..MEMB_4 + adverse selection + policies)
        double alpha = mr.low_risk_exit_beta_a;
        double beta_p = mr.low_risk_exit_beta_b;
        if (memb_regime == 0) { alpha = 2.0; beta_p = 18.0; }
        else if (memb_regime == 1) { alpha = 3.2; beta_p = 12.0; }
        else if (memb_regime == 2) { alpha = 4.5; beta_p = 8.0; }
        else if (memb_regime == 3) { alpha = 2.8; beta_p = 10.0; }
        else if (memb_regime == 4) { alpha = 3.8; beta_p = 9.0; }

        double exit_draw = rng.beta(alpha, beta_p);
        double exit_prop = 0.004 * exit_draw * ep.exit_elasticity;

        if (memb_regime == 4 && ((e % 3) == 0)) {
            exit_prop *= 1.55;
        }
        if (member_exit_wave) {
            exit_prop += 0.0032 * (0.7 + 0.6 * pstate.low_risk_share[e]);
        }
        if (pol == 1) {
            // Retains low-risk, pushes high-risk out
            exit_prop *= (1.18 - 0.45 * pstate.low_risk_share[e]);
        } else if (pol == 4) {
            // Deductible & coinsurance raises member exit
            exit_prop *= 1.28;
        } else if (pol == 5) {
            exit_prop *= 1.08;
        } else if (pol == 7) {
            exit_prop *= (1.0 - 0.35 * eff_subsidy);
        }

        // Adverse selection shift: low-risk share drops when low-risk members exit
        if (memb_regime == 2 || member_exit_wave) {
            pstate.low_risk_share[e] = std::max(0.15, pstate.low_risk_share[e] - 0.0005);
        }

        std::int64_t withdraw = static_cast<std::int64_t>(static_cast<double>(pstate.insured_value[e]) * exit_prop);
        const std::int64_t avail_val = pstate.insured_value[e] + enroll;
        if (withdraw + expire > avail_val) {
            const std::int64_t excess = (withdraw + expire) - avail_val;
            if (withdraw >= excess) withdraw -= excess;
            else {
                expire = std::max<std::int64_t>(0, avail_val - withdraw);
            }
        }

        pstate.insured_value[e] = avail_val - withdraw - expire;
        pstate.enrolled_value[e] += enroll;
        pstate.withdrawn_value[e] += withdraw;
        pstate.expired_value[e] += expire;
        pstate.total_member_exit_unit += withdraw;
        pool_recent_loss[e] = static_cast<std::int64_t>(static_cast<double>(pool_recent_loss[e]) * 0.85);
    }
}

} // namespace gye
