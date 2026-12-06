#include "claims.hpp"

#include <algorithm>
#include <cmath>
#include "catalogs.hpp"
#include "ecosystems.hpp"

namespace gye {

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
    std::int64_t& total_reinsurance_received) {
    const auto& profs = ecosystem_profiles();
    const auto& adj_cat = claim_adjudication_catalog_a();
    const bool reins_failure = (disruption == 6 && tick >= 210 && tick < 420);

    // Compute total open loss across federation for MutualSolidarity / NeedFirst
    double total_open_loss = 0.0;
    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const std::int64_t filed_valid = hstate.tick_claims_filed[e];
        const std::int64_t filed_fraud = hstate.tick_fraud_claims[e];
        cstate.open_claims[e] += filed_valid + filed_fraud;
        cstate.filed_claims[e] += filed_valid + filed_fraud;
        const std::int64_t used_loss = (pol == 3 || pol == 8)
            ? hstate.tick_index_loss_unit[e]
            : hstate.tick_loss_unit[e];
        cstate.open_loss_fund[e] += used_loss;
        total_open_loss += static_cast<double>(cstate.open_loss_fund[e]);
        pool_recent_loss[e] += used_loss;
    }

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const auto& ep = profs[e];
        const auto& ac = adj_cat[e * NUM_FAMILIES + (e % NUM_FAMILIES)];

        // Basis risk gap when index payout differs from actual loss
        if (pol == 3 || pol == 8) {
            const std::int64_t diff = std::abs(hstate.tick_loss_unit[e] - hstate.tick_index_loss_unit[e]);
            cstate.total_basis_risk_gap += diff;
        } else {
            // Small residual verification discrepancy under field inspection
            cstate.total_basis_risk_gap += std::abs(hstate.tick_loss_unit[e] - hstate.tick_index_loss_unit[e]) / 8;
        }

        if (cstate.open_claims[e] <= 0) continue;

        // Reinsurance stop-loss recovery (POL_2 / POL_8)
        if (pol == 2 || pol == 8) {
            const std::int64_t attach = static_cast<std::int64_t>(static_cast<double>(ep.initial_reserve_base) * 0.0015 * cap_mult);
            if (hstate.tick_loss_unit[e] > attach) {
                double rec_rate = 0.90;
                if (reins_failure) rec_rate *= 0.45;
                const std::int64_t rec = static_cast<std::int64_t>(
                    static_cast<double>(hstate.tick_loss_unit[e] - attach) * rec_rate);
                if (rec > 0) {
                    pool_reserve[e] += rec;
                    total_reinsurance_received += rec;
                }
            }
        }

        // Adjudication capacity
        std::size_t adj_cap = static_cast<std::size_t>(static_cast<double>(ep.adjudication_cap) * cap_mult);
        if (pol == 3 || pol == 8) {
            adj_cap = (adj_cap * 3) / 2; // Index triggers process faster
        }
        const std::int64_t to_process = std::min<std::int64_t>(cstate.open_claims[e], static_cast<std::int64_t>(adj_cap));

        // Deny invalid/fraud/deductible-filtered claims
        double deny_rate = 0.06 + (hstate.tick_fraud_claims[e] > 0 ? 0.24 : 0.0);
        if (pol == 4) deny_rate += 0.12;
        std::int64_t denied = static_cast<std::int64_t>(static_cast<double>(to_process) * std::min(0.65, deny_rate) + 0.5);
        if (denied > to_process) denied = to_process;
        std::int64_t eligible = to_process - denied;

        // Distinct payout rule scaling (RULE_0..RULE_5)
        double rule_mult = 1.0;
        const double res_ratio = static_cast<double>(pool_reserve[e]) /
            std::max(1.0, static_cast<double>(ep.initial_reserve_base) * cap_mult);
        const double need_ratio = static_cast<double>(cstate.open_loss_fund[e]) /
            std::max(1.0, static_cast<double>(insured_value[e]));

        switch (rule) {
            case 0: // EqualPayout
                rule_mult = 0.90;
                break;
            case 1: // LossProportional
                rule_mult = 1.00;
                break;
            case 2: // NeedFirst
                rule_mult = (need_ratio > 0.04) ? 1.15 : 0.82;
                break;
            case 3: // ReserveProtect
                rule_mult = (res_ratio < 0.40) ? std::max(0.35, res_ratio * 1.8) : 0.98;
                break;
            case 4: // MutualSolidarity
                rule_mult = (total_open_loss > 0.0 && cstate.open_loss_fund[e] > 0) ? 1.05 : 0.92;
                break;
            case 5: // AdaptiveCoinsurance
                rule_mult = std::clamp(0.65 + 0.30 * std::min(1.0, res_ratio), 0.65, 0.95);
                break;
            default:
                break;
        }

        // Coinsurance & deductible policy (POL_4)
        double pol_payout_mult = (pol == 4) ? (1.0 - ac.coinsurance_frac - 0.10) : 1.0;
        pol_payout_mult = std::max(0.45, pol_payout_mult);

        // Compute payout fund needed
        const double avg_claim_fund = static_cast<double>(cstate.open_loss_fund[e]) /
            std::max<double>(1.0, static_cast<double>(cstate.open_claims[e]));
        std::int64_t desired_fund = static_cast<std::int64_t>(
            avg_claim_fund * static_cast<double>(eligible) * rule_mult * pol_payout_mult + 0.5);

        std::int64_t paid_claims_cnt = eligible;
        std::int64_t paid_fund = desired_fund;
        if (paid_fund > pool_reserve[e]) {
            if (desired_fund > 0 && pool_reserve[e] > 0) {
                const double frac = static_cast<double>(pool_reserve[e]) / static_cast<double>(desired_fund);
                paid_claims_cnt = static_cast<std::int64_t>(static_cast<double>(eligible) * frac);
                paid_fund = pool_reserve[e];
            } else {
                paid_claims_cnt = 0;
                paid_fund = 0;
            }
        }

        pool_reserve[e] -= paid_fund;
        cstate.total_claims_paid_fund += paid_fund;
        cstate.open_loss_fund[e] = std::max<std::int64_t>(0, cstate.open_loss_fund[e] - paid_fund);
        cstate.open_claims[e] -= (paid_claims_cnt + denied);
        cstate.paid_claims[e] += paid_claims_cnt;
        cstate.denied_claims[e] += denied;

        // Payout delay distribution
        if (paid_claims_cnt > 0) {
            int delay = (pol == 3 || pol == 8) ? ac.index_delay_ticks : ac.base_delay_ticks;
            const double extra_lam = (pol == 3 || pol == 8) ? 3.5 : 5.5;
            delay += static_cast<int>(rng.poisson(extra_lam + (res_ratio < 0.40 ? 4.0 : 0.8)));
            if (delay < 0) delay = 0;
            if (delay > 63) delay = 63;
            cstate.payout_delay_hist[static_cast<std::size_t>(delay)] += paid_claims_cnt;
            cstate.total_delay_samples += paid_claims_cnt;
        }
    }
}

} // namespace gye
