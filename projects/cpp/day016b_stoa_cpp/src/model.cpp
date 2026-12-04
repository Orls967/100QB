#include "model.hpp"
#include <algorithm>
#include <array>

namespace stoa {

namespace {

constexpr std::array<double, NUM_DEMAND_REGIMES> ZIPF_EXPONENTS = {
    0.65, 0.80, 0.95, 1.10, 1.25, 1.40, 1.55, 1.70, 1.85
};

constexpr std::array<double, NUM_WEAR_REGIMES> WEAR_RATES = {
    0.018, 0.028, 0.042, 0.060, 0.085
};

constexpr std::array<double, NUM_CAP_LEVELS> CAP_MULTS = {
    0.65, 0.85, 1.05, 1.30
};

} // namespace

PolicyLevers resolve_policy_levers(PolicyId pol) {
    PolicyLevers lv;
    switch (pol) {
        case PolicyId::POL_0_Control:
            break;
        case PolicyId::POL_1_FrequentCatalogSync:
            lv.sync_period = 6;
            lv.handling_cost_mult = 1.06;
            break;
        case PolicyId::POL_2_ShorterLoanPeriod:
            // Non-monotonic trade-off: higher turnover & filled_ratio, higher wear & handling cost
            lv.loan_days_factor = 0.60;
            lv.wear_mult = 1.38;
            lv.handling_cost_mult = 1.24;
            break;
        case PolicyId::POL_3_PreventiveBindingRepair:
            lv.wear_mult = 0.62;
            lv.preventive_boost = 0.085;
            lv.handling_cost_mult = 1.12;
            break;
        case PolicyId::POL_4_FrequentInterlibraryCourier:
            lv.courier_cap_mult = 1.45;
            lv.interlib_delay_mult = 0.68;
            lv.handling_cost_mult = 1.15;
            break;
        case PolicyId::POL_5_PopularTitleCopies:
            lv.popular_stock_boost = 0.35;
            lv.handling_cost_mult = 1.14;
            break;
        case PolicyId::POL_6_MemberLoanCap:
            lv.demand_cap_mult = 0.84;
            lv.wear_mult = 0.88;
            lv.handling_cost_mult = 0.95;
            break;
        case PolicyId::POL_7_CollectivePrebooking:
            lv.rejection_cut = 0.30;
            lv.handling_cost_mult = 1.05;
            break;
        case PolicyId::POL_8_BalancedPackage:
            lv.sync_period = 12;
            lv.wear_mult = 0.82;
            lv.preventive_boost = 0.04;
            lv.courier_cap_mult = 1.20;
            lv.interlib_delay_mult = 0.85;
            lv.handling_cost_mult = 1.18;
            break;
    }
    return lv;
}

ScenarioMetrics simulate_scenario(
    const Registry& reg,
    const PairNetwork& net,
    ScenarioScratch& scratch,
    const ScenarioParams& params,
    bool placebo_zero_label) {

    const PolicyId effective_pol = placebo_zero_label
                                       ? PolicyId::POL_0_Control
                                       : static_cast<PolicyId>(params.policy);
    const PolicyLevers lv = resolve_policy_levers(effective_pol);

    // Reference ecosystem for scenario-level heterogeneity (paired across all 9 policies in CRN block)
    const int32_t block_id = params.scenario_id / NUM_POLICIES;
    const int32_t eco_idx = block_id % NUM_ECOSYSTEMS;
    const EcoDef& eco = reg.ecosystems()[static_cast<size_t>(eco_idx)];

    // Disturbance multipliers
    double demand_dist_mult = 1.0;
    double cap_dist_mult = 1.0;
    double wear_dist_mult = 1.0;
    double drift_dist_mult = 1.0;
    double courier_dist_mult = 1.0;
    double extra_loss_prob = 0.002;

    switch (static_cast<DisturbanceId>(params.disturbance)) {
        case DisturbanceId::D0_Nominal:
            break;
        case DisturbanceId::D1_WarehouseFlood:
            extra_loss_prob = 0.018;
            cap_dist_mult = 0.85;
            break;
        case DisturbanceId::D2_ExamSurge:
            demand_dist_mult = 1.45;
            break;
        case DisturbanceId::D3_BudgetCut:
            cap_dist_mult = 0.72;
            courier_dist_mult = 0.75;
            break;
        case DisturbanceId::D4_CatalogSyncError:
            drift_dist_mult = 2.25;
            break;
        case DisturbanceId::D5_MoldInfestation:
            wear_dist_mult = 1.60;
            extra_loss_prob = 0.010;
            break;
        case DisturbanceId::D6_CourierDisruption:
            courier_dist_mult = 0.55;
            break;
        case DisturbanceId::D7_EpidemicClosure:
            cap_dist_mult = 0.68;
            demand_dist_mult = 0.88;
            break;
        case DisturbanceId::D8_MassLoss:
            extra_loss_prob = 0.024;
            break;
        case DisturbanceId::D9_ArchiveFire:
            wear_dist_mult = 1.45;
            extra_loss_prob = 0.020;
            drift_dist_mult = 1.50;
            break;
    }

    const double base_cap = CAP_MULTS[static_cast<size_t>(params.capacity_level)] *
                            eco.base_capacity * cap_dist_mult;
    const double zipf_alpha = std::clamp(
        ZIPF_EXPONENTS[static_cast<size_t>(params.demand_regime)] + eco.zipf_alpha_offset,
        0.45,
        2.20);
    const double base_wear = WEAR_RATES[static_cast<size_t>(params.wear_regime)] *
                             (eco.base_wear_rate / 0.03);

    scratch.zipf.init(NUM_TITLE_TIERS, zipf_alpha);
    scratch.catalog.reset(eco.base_drift_rate, lv.sync_period);
    scratch.queue.reset(static_cast<QueueRuleId>(params.queue_rule));
    scratch.wear.reset(
        base_wear,
        0.24,
        lv.preventive_boost,
        lv.popular_stock_boost);

    // Evaluate all 1,039,380 directed pairs for this scenario
    ScenarioParams eval_params = params;
    if (placebo_zero_label) {
        eval_params.policy = 0;
    }
    const AllPairsResult pairs_res = eval_all_pairs(
        net,
        scratch.pair_scratch,
        eval_params,
        base_cap,
        -1,
        -1,
        0);

    // 630-step stochastic dynamics with CRN seed
    Xoshiro256pp rng(params.crn_seed);
    Ledger ledger{};
    int64_t wait_steps_total = 0;
    int64_t wait_events = 0;
    double handling_cost_acc = 0.0;

    const double interlib_ratio_net =
        static_cast<double>(pairs_res.interlibrary_links) /
        static_cast<double>(std::max<int64_t>(1, pairs_res.observed_pairs));

    const int32_t pol7_batch_bonus = (effective_pol == PolicyId::POL_7_CollectivePrebooking) ? 1 : 0;
    const int32_t pol7_wait_bonus = (effective_pol == PolicyId::POL_7_CollectivePrebooking) ? 4 : 0;
    const int32_t local_cap_base = std::max(1, static_cast<int32_t>(
        (5.0 * base_cap * (1.0 / lv.loan_days_factor)) + 0.5)) + pol7_batch_bonus;
    const int32_t interlib_cap_base = std::max(1, static_cast<int32_t>(
        (3.0 * base_cap * lv.courier_cap_mult * courier_dist_mult * (0.6 + interlib_ratio_net)) + 0.5));
    const int32_t max_wait_steps = std::max(4, static_cast<int32_t>(
        16.0 * lv.interlib_delay_mult + 0.5)) + pol7_wait_bonus;

    for (int32_t step = 1; step <= NUM_STEPS; ++step) {
        scratch.catalog.apply_drift_step(step, rng, drift_dist_mult);
        scratch.catalog.reconcile_sync(step);

        // Stochastic arrivals per step
        double mean_arr = (7.0 + 3.0 * eco.base_capacity) * demand_dist_mult * lv.demand_cap_mult;
        double noise_arr = rng.normal_sample() * 1.4;
        int32_t arrivals = std::clamp(static_cast<int32_t>(mean_arr + noise_arr + 0.5), 1, 24);

        int32_t avail_local = local_cap_base;
        int32_t avail_inter = interlib_cap_base;

        for (int32_t a = 0; a < arrivals; ++a) {
            ++ledger.requested;
            int32_t tier = scratch.zipf.sample_title(rng);

            // Popular title copy boost (POL_5) helps top 4 tiers
            bool extra_copy_avail = (tier < 4) && (rng.uniform_01() < lv.popular_stock_boost);

            // Check catalog phantom hit (cannot fill request)
            if (scratch.catalog.is_phantom_hit(tier, rng)) {
                ++ledger.phantom_hits;
                // Must wait in hold queue or be rejected if queue full
                int32_t prio = (tier < 4) ? 2 : 1;
                if (!scratch.queue.enqueue_request(tier, prio, max_wait_steps, true)) {
                    ++ledger.rejected;
                }
                continue;
            }

            // Physical copy condition check
            double cond = scratch.wear.apply_loan_wear(tier, lv.wear_mult * wear_dist_mult, rng);
            if (scratch.wear.should_withdraw(tier) || cond < 0.24) {
                ++ledger.failed_damaged_or_lost;
                continue;
            }

            bool prefer_interlib = (rng.uniform_01() < eco.interlib_bias) && !extra_copy_avail;
            if (!prefer_interlib && avail_local > 0) {
                --avail_local;
                ++ledger.filled_local;
                handling_cost_acc += 1.0 * lv.handling_cost_mult;
            } else if (prefer_interlib && avail_inter > 0) {
                --avail_inter;
                ++ledger.filled_interlibrary;
                handling_cost_acc += 1.65 * lv.handling_cost_mult;
            } else {
                // Queue or reject
                double rej_prob = 0.08 * (1.0 - lv.rejection_cut);
                if (rng.uniform_01() < rej_prob) {
                    ++ledger.rejected;
                } else {
                    int32_t prio = (tier < 4) ? 3 : 1;
                    if (effective_pol == PolicyId::POL_7_CollectivePrebooking && (tier % 2 == 0)) {
                        prio += 2;
                    }
                    if (!scratch.queue.enqueue_request(tier, prio, max_wait_steps, prefer_interlib)) {
                        ++ledger.rejected;
                    }
                }
            }
        }

        // Dispatch queued holds using remaining capacity
        QueueDispatchResult qres = scratch.queue.advance_and_dispatch(
            std::max(0, avail_local),
            std::max(0, avail_inter));
        ledger.filled_local += qres.dispatched_local;
        ledger.filled_interlibrary += qres.dispatched_interlib;
        ledger.rejected += qres.expired_rejected;
        wait_steps_total += qres.wait_steps_accum;
        wait_events += qres.wait_count;
        handling_cost_acc += static_cast<double>(qres.dispatched_local) * 1.1 * lv.handling_cost_mult +
                             static_cast<double>(qres.dispatched_interlib) * 1.8 * lv.handling_cost_mult;

        // Periodic maintenance & replacement
        scratch.wear.maintain_and_reconcile(
            step,
            lv.preventive_boost > 0.0,
            extra_loss_prob,
            rng);
    }

    ledger.queued_end = scratch.queue.size();

    ScenarioMetrics m;
    m.scenario_id = params.scenario_id;
    m.disturbance = params.disturbance;
    m.demand_regime = params.demand_regime;
    m.wear_regime = params.wear_regime;
    m.capacity_level = params.capacity_level;
    m.queue_rule = params.queue_rule;
    m.policy = params.policy;

    m.observed_pairs = pairs_res.observed_pairs;
    m.missing_pairs = pairs_res.missing_pairs;
    m.self_pairs = pairs_res.self_pairs;
    m.ledger = ledger;
    m.pair_hash = pairs_res.pair_hash;

    const double req_d = static_cast<double>(std::max<int64_t>(1, ledger.requested));
    const int64_t filled_total = ledger.filled_local + ledger.filled_interlibrary;
    m.filled_ratio = static_cast<double>(filled_total) / req_d;
    m.interlibrary_share = static_cast<double>(ledger.filled_interlibrary) /
                           static_cast<double>(std::max<int64_t>(1, filled_total));
    m.wait_mean = (wait_events > 0)
                      ? (static_cast<double>(wait_steps_total) / static_cast<double>(wait_events))
                      : 0.0;
    m.damage_loss_ratio = static_cast<double>(ledger.failed_damaged_or_lost) / req_d;
    m.phantom_hold_ratio = static_cast<double>(ledger.phantom_hits) / req_d;
    m.handling_cost_idx = handling_cost_acc / req_d;
    m.avg_condition_end = scratch.wear.mean_condition();
    m.queue_pressure_idx = static_cast<double>(ledger.queued_end + ledger.rejected) / req_d;

    return m;
}

} // namespace stoa
