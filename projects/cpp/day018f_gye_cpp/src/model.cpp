#include "model.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <thread>
#include "claims.hpp"
#include "ecosystems.hpp"
#include "hazard.hpp"
#include "premium.hpp"
#include "reserve.hpp"
#include "rng.hpp"

namespace gye {

namespace {

double compute_median_delay(const ClaimQueueState& cstate) {
    if (cstate.total_delay_samples <= 0) return 0.0;
    const std::int64_t half = (cstate.total_delay_samples + 1) / 2;
    std::int64_t cum = 0;
    for (std::size_t d = 0; d < 64; ++d) {
        cum += cstate.payout_delay_hist[d];
        if (cum >= half) return static_cast<double>(d);
    }
    return 63.0;
}

} // namespace

ScenarioResult run_scenario(
    const Registry& reg,
    WorkerScratch& ws,
    const ScenarioSpec& spec,
    std::vector<TraceRecord>* trace_out) {
    static constexpr double kCapMult[NUM_CAP_LEVELS] = {0.72, 1.00, 1.32, 1.65};
    const double cap_mult = kCapMult[spec.cap_level % NUM_CAP_LEVELS];
    const std::size_t eff_pol = spec.placebo_mode ? 0 : spec.pol;

    Rng rng(spec.seed);
    const auto& profs = ecosystem_profiles();

    PremiumState pstate;
    HazardState hstate;
    ClaimQueueState cstate;
    std::array<std::int64_t, NUM_ECOSYSTEMS> pool_reserve{};
    std::array<std::int64_t, NUM_ECOSYSTEMS> pool_recent_loss{};

    std::int64_t init_reserve_total = 0;
    std::int64_t init_insured_total = 0;
    std::int64_t init_open_claims_total = 0;

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const auto& ep = profs[e];
        const std::int64_t r0 = static_cast<std::int64_t>(static_cast<double>(ep.initial_reserve_base) * cap_mult);
        const std::int64_t i0 = ep.initial_insured_base;
        const std::int64_t c0 = 2;
        pool_reserve[e] = r0;
        pstate.initial_insured_value[e] = i0;
        pstate.insured_value[e] = i0;
        pstate.low_risk_share[e] = 0.52;
        cstate.initial_open_claims[e] = c0;
        cstate.open_claims[e] = c0;
        cstate.open_loss_fund[e] = c0 * 12;

        init_reserve_total += r0;
        init_insured_total += i0;
        init_open_claims_total += c0;
    }

    std::int64_t total_reins_received = 0;
    std::int64_t internal_transfer_vol = 0;
    std::int64_t max_depletion = 0;
    std::size_t recovery_ticks_sum = 0;
    std::size_t recovery_events = 0;

    char sc_name[32];
    std::snprintf(sc_name, sizeof(sc_name), "sc_%05zu", spec.id);

    for (std::size_t tick = 0; tick < NUM_TICKS; ++tick) {
        CollectPremiumsAndPoolReserve(
            tick, eff_pol, spec.memb_regime, spec.disruption,
            cap_mult, 1.0, rng, pstate, pool_reserve, pool_recent_loss);

        SimulateCorrelatedCropLoss(
            tick, spec.haz_regime, spec.disruption,
            pstate.insured_value, pstate.low_risk_share, rng, hstate);

        AdjudicateAndPayClaims(
            tick, eff_pol, spec.payout_rule, spec.disruption,
            cap_mult, hstate, pstate.insured_value, rng,
            cstate, pool_reserve, pool_recent_loss, total_reins_received);

        apply_solidarity_transfers(
            eff_pol, spec.haz_regime, pool_reserve, pool_recent_loss, internal_transfer_vol);

        std::int64_t cur_res = 0;
        for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
            cur_res += pool_reserve[e];
        }
        if (init_reserve_total > cur_res) {
            const std::int64_t depl = init_reserve_total - cur_res;
            if (depl > max_depletion) max_depletion = depl;
        }
        if (cur_res >= init_reserve_total && max_depletion > 0 && recovery_events < 12) {
            recovery_ticks_sum += (tick % TICKS_PER_SEASON) + 1;
            recovery_events += 1;
        }

        if (trace_out && (tick % 105 == 0 || tick == NUM_TICKS - 1)) {
            trace_out->push_back({sc_name, tick, "pool_tick_checkpoint"});
        }
    }

    const PairSummary ps = EvaluateAllPairs(reg, ws, spec.id);

    std::int64_t final_reserve_total = 0;
    std::int64_t final_insured_total = 0;
    std::int64_t enrolled_total = 0;
    std::int64_t withdrawn_total = 0;
    std::int64_t expired_total = 0;
    std::int64_t filed_total = 0;
    std::int64_t paid_total = 0;
    std::int64_t denied_total = 0;
    std::int64_t final_open_total = 0;

    for (std::size_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        final_reserve_total += pool_reserve[e];
        final_insured_total += pstate.insured_value[e];
        enrolled_total += pstate.enrolled_value[e];
        withdrawn_total += pstate.withdrawn_value[e];
        expired_total += pstate.expired_value[e];
        filed_total += cstate.filed_claims[e];
        paid_total += cstate.paid_claims[e];
        denied_total += cstate.denied_claims[e];
        final_open_total += cstate.open_claims[e];
    }

    ReserveLedger rl{
        init_reserve_total,
        pstate.total_premium_collected,
        total_reins_received,
        cstate.total_claims_paid_fund,
        pstate.total_admin_cost,
        pstate.total_reinsurance_premium,
        final_reserve_total
    };
    ClaimsLedger cl{
        init_open_claims_total,
        filed_total,
        paid_total,
        denied_total,
        final_open_total
    };
    InsuredLedger il{
        init_insured_total,
        enrolled_total,
        withdrawn_total,
        expired_total,
        final_insured_total
    };

    const std::int64_t max_res = std::max({std::abs(rl.residual()), std::abs(cl.residual()), std::abs(il.residual())});

    ScenarioResult res;
    res.scenario_id = spec.id;
    res.disruption = spec.disruption;
    res.haz_regime = spec.haz_regime;
    res.memb_regime = spec.memb_regime;
    res.cap_level = spec.cap_level;
    res.payout_rule = spec.payout_rule;
    res.pol = spec.pol;

    res.expected_pairs = ps.expected_pairs;
    res.observed_pairs = ps.observed_pairs;
    res.missing_pairs = ps.missing_pairs;
    res.self_pairs = ps.self_pairs;

    res.initial_reserve_fund_unit = rl.initial_reserve_fund_unit;
    res.premium_collected_fund_unit = rl.premium_collected_fund_unit;
    res.reinsurance_received_fund_unit = rl.reinsurance_received_fund_unit;
    res.claims_paid_fund_unit = rl.claims_paid_fund_unit;
    res.admin_cost_fund_unit = rl.admin_cost_fund_unit;
    res.reinsurance_premium_paid_fund_unit = rl.reinsurance_premium_paid_fund_unit;
    res.final_reserve_fund_unit = rl.final_reserve_fund_unit;
    res.reserve_depletion_unit = max_depletion;

    res.initial_open_claim_unit = cl.initial_open_claim_unit;
    res.filed_claim_unit = cl.filed_claim_unit;
    res.paid_claim_unit = cl.paid_claim_unit;
    res.denied_claim_unit = cl.denied_claim_unit;
    res.final_open_claim_unit = cl.final_open_claim_unit;

    res.initial_insured_value_unit = il.initial_insured_value_unit;
    res.enrolled_value_unit = il.enrolled_value_unit;
    res.withdrawn_value_unit = il.withdrawn_value_unit;
    res.expired_value_unit = il.expired_value_unit;
    res.final_insured_value_unit = il.final_insured_value_unit;

    res.member_exit_unit = pstate.total_member_exit_unit;
    res.basis_risk_gap_unit = cstate.total_basis_risk_gap;
    res.median_payout_delay_tick = compute_median_delay(cstate);
    res.solvency_ratio = static_cast<double>(final_reserve_total) / std::max(1.0, static_cast<double>(init_reserve_total));
    res.loss_correlation_index = hstate.corr_accum / std::max<std::size_t>(1, hstate.corr_samples);
    res.insured_value_retention_ratio = static_cast<double>(final_insured_total) /
        std::max(1.0, static_cast<double>(init_insured_total + enrolled_total));
    res.median_recovery_tick = recovery_events > 0
        ? (static_cast<double>(recovery_ticks_sum) / static_cast<double>(recovery_events))
        : static_cast<double>(TICKS_PER_SEASON);
    res.pair_score_mean = ps.score_sum / static_cast<double>(DIRECTED_PAIRS);
    res.max_ledger_residual = max_res;
    return res;
}

std::vector<ScenarioResult> run_parallel(
    const Registry& reg,
    const std::vector<ScenarioSpec>& specs,
    std::size_t workers,
    std::vector<TraceRecord>* trace_out) {
    const std::size_t n = specs.size();
    std::vector<ScenarioResult> out(n);
    if (n == 0) return out;
    const std::size_t nw = std::max<std::size_t>(1, std::min(workers, n));
    std::vector<std::vector<TraceRecord>> local_traces(nw);
    std::vector<std::thread> threads;
    threads.reserve(nw);

    for (std::size_t w = 0; w < nw; ++w) {
        const std::size_t begin = (w * n) / nw;
        const std::size_t end = ((w + 1) * n) / nw;
        threads.emplace_back([&, w, begin, end]() {
            WorkerScratch ws = WorkerScratch::create(reg);
            std::vector<TraceRecord>* tr_ptr = (trace_out != nullptr && w == 0) ? &local_traces[w] : nullptr;
            for (std::size_t i = begin; i < end; ++i) {
                std::vector<TraceRecord>* use_tr = (tr_ptr != nullptr && i < begin + 2) ? tr_ptr : nullptr;
                out[i] = run_scenario(reg, ws, specs[i], use_tr);
            }
        });
    }
    for (auto& th : threads) th.join();
    if (trace_out != nullptr) {
        for (const auto& lt : local_traces) {
            trace_out->insert(trace_out->end(), lt.begin(), lt.end());
        }
    }
    return out;
}

} // namespace gye
