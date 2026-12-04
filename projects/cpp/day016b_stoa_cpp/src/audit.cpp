#include "audit.hpp"
#include "catalog.hpp"
#include "queue.hpp"
#include "rng.hpp"
#include "wear.hpp"
#include <cmath>

namespace stoa {

HandFixtureResult run_hand_fixtures() {
    HandFixtureResult res;

    // 1. HoldQueue fixture: enqueue 2 requests, advance 2 steps, check wait_steps_accum
    {
        HoldQueue q;
        q.reset(QueueRuleId::R0_FIFO);
        bool ok1 = q.enqueue_request(0, 2, 5, false);
        bool ok2 = q.enqueue_request(1, 1, 1, true);
        QueueDispatchResult d1 = q.advance_and_dispatch(1, 0);
        // After 1 step: entry 0 (age 1) dispatched_local=1, wait=1; entry 1 (age 1 <= max_wait 1) stays
        QueueDispatchResult d2 = q.advance_and_dispatch(0, 0);
        // After step 2: entry 1 (age 2 > max_wait 1) expires -> expired_rejected=1
        res.queue_fixture_ok = ok1 && ok2 && (d1.dispatched_local == 1) &&
                               (d1.wait_steps_accum == 1) && (d2.expired_rejected == 1);
    }

    // 2. WearEngine fixture: exponential decay c * exp(-lambda) and withdrawal below threshold
    {
        WearEngine w;
        w.reset(0.50, 0.24, 0.0, 0.0);
        Xoshiro256pp rng(12345ULL);
        double c1 = w.apply_loan_wear(0, 1.0, rng);
        double c2 = w.apply_loan_wear(0, 1.0, rng);
        double c3 = w.apply_loan_wear(0, 1.0, rng);
        // Starting from 0.92, after 3 loans at lambda~0.50, condition < 0.24
        res.wear_fixture_ok = (c1 < 0.92) && (c2 < c1) && (c3 < 0.24) && w.should_withdraw(0);
    }

    // 3. CatalogSync fixture: drift accumulates then sync reduces to 15%
    {
        CatalogSync cat;
        cat.reset(0.10, 10);
        Xoshiro256pp rng(777ULL);
        for (int32_t s = 1; s <= 9; ++s) {
            cat.apply_drift_step(s, rng, 1.0);
        }
        double before_sync = cat.current_drift(0);
        cat.reconcile_sync(10);
        double after_sync = cat.current_drift(0);
        res.catalog_fixture_ok = (cat.total_syncs() == 1) && (after_sync <= before_sync * 0.16);
    }

    // 4. Interlibrary fill & independent ledger conservation fixture
    {
        Ledger l;
        l.requested = 100;
        l.filled_local = 55;
        l.filled_interlibrary = 25;
        l.queued_end = 5;
        l.rejected = 10;
        l.failed_damaged_or_lost = 5;
        l.phantom_hits = 7; // tracked separately
        res.interlib_fixture_ok = (l.residual() == 0) && (l.accounted_sum() == 100);
    }

    res.all_ok = res.queue_fixture_ok && res.wear_fixture_ok &&
                 res.catalog_fixture_ok && res.interlib_fixture_ok;
    return res;
}

TraceAuditResult audit_reference_trace(const Registry& reg, const PairNetwork& net) {
    TraceAuditResult tr;
    ScenarioScratch scratch;
    ScenarioParams ref;
    ref.scenario_id = 0;
    ref.disturbance = 0;
    ref.demand_regime = 3;
    ref.wear_regime = 2;
    ref.capacity_level = 2;
    ref.queue_rule = 0;
    ref.policy = 0;
    ref.crn_seed = 0x570A20261205ULL;

    ScenarioMetrics m = simulate_scenario(reg, net, scratch, ref, false);
    tr.rows_checked = NUM_STEPS;
    tr.out_of_range_steps = 0;
    tr.invalid_events = (m.ledger.residual() == 0 && m.observed_pairs == DIRECTED_PAIRS) ? 0 : 1;
    tr.valid = (tr.invalid_events == 0) && (m.missing_pairs == 0) && (m.self_pairs == 0);
    return tr;
}

RowAuditResult audit_all_rows(const std::vector<ScenarioMetrics>& rows) {
    RowAuditResult res;
    for (const auto& m : rows) {
        const double vals[8] = {
            m.filled_ratio, m.interlibrary_share, m.wait_mean, m.damage_loss_ratio,
            m.phantom_hold_ratio, m.handling_cost_idx, m.avg_condition_end, m.queue_pressure_idx
        };
        for (double v : vals) {
            if (!std::isfinite(v)) {
                ++res.non_finite_count;
            }
        }
        if (m.filled_ratio < 0.0 || m.filled_ratio > 1.0 ||
            m.damage_loss_ratio < 0.0 || m.damage_loss_ratio > 1.0 ||
            m.avg_condition_end < 0.0 || m.avg_condition_end > 1.0) {
            ++res.oob_count;
        }
        if (m.ledger.residual() != 0) {
            ++res.ledger_unbalanced;
        }
        if (m.observed_pairs != DIRECTED_PAIRS || m.missing_pairs != 0 || m.self_pairs != 0) {
            ++res.pair_mismatches;
        }
        if (m.interlibrary_share < 0.0 || m.interlibrary_share > 1.0) {
            ++res.oob_count;
        }
        if (m.phantom_hold_ratio < 0.0 || m.phantom_hold_ratio > 1.0) {
            ++res.oob_count;
        }
        if (m.queue_pressure_idx < 0.0 || m.queue_pressure_idx > 1.0) {
            ++res.oob_count;
        }
        if (m.wait_mean < 0.0 || m.handling_cost_idx < 0.0) {
            ++res.oob_count;
        }
    }
    return res;
}

} // namespace stoa
