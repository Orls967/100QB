#pragma once

#include "parcel.hpp"
#include "registry.hpp"
#include "rng.hpp"

#include <cstdint>
#include <vector>

namespace catasto {

struct CaseRecord {
    int case_id;
    int parcel_idx;
    int opened_tick;
    int64_t area_unit;
    double overlap_ratio;
    bool is_smallholder;
    bool in_mediation;
    bool in_court;
    bool closed;
    int64_t estimated_cost;
    int64_t owner_loss;
};

struct CaseLedger {
    int64_t opened_case_unit = 0;
    int64_t mediated_resolved_case_unit = 0;
    int64_t court_resolved_case_unit = 0;
    int64_t withdrawn_case_unit = 0;
    int64_t pending_final_case_unit = 0;

    int64_t residual() const {
        return opened_case_unit - (mediated_resolved_case_unit + court_resolved_case_unit +
                                   withdrawn_case_unit + pending_final_case_unit);
    }
};

struct DisputeContext {
    int rule_id;
    int policy_id;
    int mediator_slots;
    int court_slots;
    int tick;
};

double compute_priority_score(const CaseRecord& c, int rule_id, int current_tick);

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
    int64_t& resolved_count_acc);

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
    int64_t& resolved_count_acc);

}  // namespace catasto
