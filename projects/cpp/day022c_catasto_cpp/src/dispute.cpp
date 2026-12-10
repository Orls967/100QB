#include "dispute.hpp"

#include <algorithm>
#include <cmath>

namespace catasto {

double compute_priority_score(const CaseRecord& c, int rule_id, int current_tick) {
    int age = std::max(1, current_tick - c.opened_tick);
    switch (rule_id) {
        case 0:  // FirstFiled
            return -static_cast<double>(c.opened_tick);
        case 1:  // LargestAreaFirst
            return static_cast<double>(c.area_unit);
        case 2:  // OldestCaseFirst
            return static_cast<double>(age) * 1.15;
        case 3:  // ProtectSmallholders
            return (c.is_smallholder ? 2.2 : 0.8) * static_cast<double>(age);
        case 4:  // MediationFirst
            return (1.0 - c.overlap_ratio) * 100.0 + static_cast<double>(age) * 0.25;
        case 5:  // CostMinimizing
        default:
            return static_cast<double>(c.area_unit) / std::max(1.0, static_cast<double>(c.estimated_cost));
    }
}

void open_and_mediate_dispute(
    CaseRecord& c,
    ParcelRecord& p,
    const EcosystemSpec& eco,
    const DisputeContext& ctx,
    Xoshiro256PP& rng,
    CaseLedger& case_ledger,
    AreaLedger& area_ledger,
    int64_t& mediation_cost_out,
    int64_t& resolution_ticks_acc,
    int64_t& resolved_count_acc) {
    if (c.closed || !c.in_mediation) return;

    double dur = rng.gamma(2.4, 3.2);
    if (ctx.policy_id == 2 || ctx.policy_id == 8) {
        dur *= 1.18;  // mandatory mediation adds deliberation ticks
    }

    double base_prob = eco.mediation_skill - 0.35 * c.overlap_ratio;
    if (ctx.policy_id == 2 || ctx.policy_id == 8) {
        base_prob += 0.20;
    }
    if (ctx.policy_id == 6 && p.terrain == TerrainKind::OpenRural) {
        base_prob += 0.12;
    }
    base_prob = std::max(0.10, std::min(0.92, base_prob));

    int64_t mcost = static_cast<int64_t>(std::llround(12.0 + 0.08 * static_cast<double>(c.area_unit)));
    mediation_cost_out += mcost;

    if (rng.uniform_u01() < base_prob) {
        c.closed = true;
        c.in_mediation = false;
        case_ledger.pending_final_case_unit -= 1;
        case_ledger.mediated_resolved_case_unit += 1;

        p.is_disputed = false;
        p.is_resolved = true;
        area_ledger.disputed_open_area_unit -= p.area_unit;
        area_ledger.resolved_area_unit += p.area_unit;

        int64_t elapsed = std::max<int64_t>(1, (ctx.tick - c.opened_tick) + static_cast<int64_t>(std::llround(dur)));
        resolution_ticks_acc += elapsed;
        resolved_count_acc += 1;
    } else {
        c.in_mediation = false;
        c.in_court = true;  // internal transfer to court queue
    }
}

void escalate_to_court(
    CaseRecord& c,
    ParcelRecord& p,
    const DisputeContext& ctx,
    Xoshiro256PP& rng,
    CaseLedger& case_ledger,
    AreaLedger& area_ledger,
    int64_t& court_cost_out,
    int64_t& owner_loss_out,
    int64_t& resolution_ticks_acc,
    int64_t& resolved_count_acc) {
    if (c.closed || !c.in_court) return;

    double heavy_cost = 28.0 + rng.lomax(2.6, 42.0);
    int64_t ccost = static_cast<int64_t>(std::llround(heavy_cost));
    court_cost_out += ccost;

    double withdraw_prob = 0.08;
    if (ctx.policy_id == 2 || ctx.policy_id == 8) {
        withdraw_prob = 0.11;
    }

    if (rng.uniform_u01() < withdraw_prob) {
        c.closed = true;
        c.in_court = false;
        case_ledger.pending_final_case_unit -= 1;
        case_ledger.withdrawn_case_unit += 1;

        p.is_disputed = false;
        p.is_voided = true;
        area_ledger.disputed_open_area_unit -= p.area_unit;
        area_ledger.voided_area_unit += p.area_unit;

        int64_t loss = static_cast<int64_t>(std::llround(0.35 * static_cast<double>(p.area_unit)));
        if (ctx.policy_id == 4) loss = static_cast<int64_t>(std::llround(0.70 * static_cast<double>(loss)));
        owner_loss_out += loss;

        int64_t elapsed = std::max<int64_t>(2, (ctx.tick - c.opened_tick) + 6);
        resolution_ticks_acc += elapsed;
        resolved_count_acc += 1;
        return;
    }

    c.closed = true;
    c.in_court = false;
    case_ledger.pending_final_case_unit -= 1;
    case_ledger.court_resolved_case_unit += 1;

    p.is_disputed = false;
    if (c.overlap_ratio > 0.38) {
        p.is_voided = true;
        area_ledger.disputed_open_area_unit -= p.area_unit;
        area_ledger.voided_area_unit += p.area_unit;
    } else {
        p.is_resolved = true;
        area_ledger.disputed_open_area_unit -= p.area_unit;
        area_ledger.resolved_area_unit += p.area_unit;
    }

    double base_loss = 0.22 * static_cast<double>(p.overlap_area_unit) + 0.15 * static_cast<double>(ccost);
    if (ctx.policy_id == 4) base_loss *= 0.70;  // title insurance fund reduces owner loss
    owner_loss_out += static_cast<int64_t>(std::llround(base_loss));

    int64_t court_dur = static_cast<int64_t>(std::llround(12.0 + rng.gamma(2.0, 5.0)));
    int64_t elapsed = std::max<int64_t>(4, (ctx.tick - c.opened_tick) + court_dur);
    resolution_ticks_acc += elapsed;
    resolved_count_acc += 1;
}

}  // namespace catasto
