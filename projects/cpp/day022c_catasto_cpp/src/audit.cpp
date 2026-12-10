#include "audit.hpp"
#include "stats.hpp"

#include <algorithm>
#include <cmath>

namespace catasto {

FixtureAuditResult run_hand_calculated_fixtures(const CadastralRegistry& reg) {
    FixtureAuditResult res{};

    // 1. Boundary error & overlap fixture
    AreaLedger al{};
    ParcelRecord p{};
    p.parcel_id = 0;
    p.eco_id = 0;
    p.cluster_id = 0;
    p.terrain = TerrainKind::OpenRural;
    p.method = SurveyMethod::TotalStation;
    p.area_unit = 100;
    p.has_duplicate_title = false;
    al.registered_area_unit = 100;
    al.clean_area_unit = 100;

    BoundaryContext bc{0, 0, 0, 10, false, false, false};
    Xoshiro256PP rng1(42);
    bool opened = detect_overlap(p, reg.ecosystems[0], bc, rng1, al);
    res.boundary_error_fixture_ok = (p.boundary_error >= 0.001 && p.boundary_error <= 0.95);
    res.overlap_fixture_ok = (opened ? (al.disputed_open_area_unit == 100 && al.clean_area_unit == 0)
                                     : (al.clean_area_unit == 100 && al.disputed_open_area_unit == 0)) &&
                             (al.residual() == 0);

    // 2. Mediation & court escalation fixture
    CaseLedger cl{};
    cl.opened_case_unit = 1;
    cl.pending_final_case_unit = 1;
    CaseRecord cr{0, 0, 10, 100, 0.25, true, true, false, false, 30, 0};
    p.is_disputed = true;
    al.clean_area_unit = 0;
    al.disputed_open_area_unit = 100;

    DisputeContext dc{0, 2, 6, 4, 25};
    int64_t mcost = 0, ccost = 0, oloss = 0, rticks = 0, rcnt = 0;
    open_and_mediate_dispute(cr, p, reg.ecosystems[0], dc, rng1, cl, al, mcost, rticks, rcnt);
    if (!cr.closed && cr.in_court) {
        escalate_to_court(cr, p, dc, rng1, cl, al, ccost, oloss, rticks, rcnt);
    }
    res.mediation_fixture_ok = (cr.closed && cl.residual() == 0 && al.residual() == 0);
    res.court_cost_fixture_ok = (mcost > 0 && ccost >= 0);

    // 3. Budget ledger fixture
    BudgetLedger bl{};
    init_budget_ledger(bl, 10000);
    apply_tick_budget_flows(bl, 2500, 900, 300, 400, 150);
    res.ledger_fixture_ok = (bl.final_budget_unit == 10750 && bl.residual() == 0 && al.residual() == 0 && cl.residual() == 0);

    res.total_passed = (res.overlap_fixture_ok ? 1 : 0) +
                       (res.mediation_fixture_ok ? 1 : 0) +
                       (res.court_cost_fixture_ok ? 1 : 0) +
                       (res.boundary_error_fixture_ok ? 1 : 0) +
                       (res.ledger_fixture_ok ? 1 : 0);
    return res;
}

VacuousProbeResult run_vacuous_detector_probes() {
    VacuousProbeResult vp{};
    vp.high_t_flagged = is_vacuous_stat(1500.0, 2.0, 0.01);
    vp.high_d_flagged = is_vacuous_stat(10.0, 65.0, 0.01);
    vp.low_se_flagged = is_vacuous_stat(2.0, 0.5, 1e-9);
    vp.probes_passed = (vp.high_t_flagged ? 1 : 0) +
                       (vp.high_d_flagged ? 1 : 0) +
                       (vp.low_se_flagged ? 1 : 0);
    return vp;
}

int count_distinct_ecosystems(const std::vector<double>& eco_scores) {
    int distinct = 0;
    for (std::size_t i = 0; i < eco_scores.size(); ++i) {
        bool unique_val = true;
        for (std::size_t j = 0; j < i; ++j) {
            if (std::fabs(eco_scores[i] - eco_scores[j]) < 1e-6) {
                unique_val = false;
                break;
            }
        }
        if (unique_val) ++distinct;
    }
    return distinct;
}

int count_constant_metric_columns(const std::vector<ScenarioResult>& results) {
    if (results.size() < 2) return 15;
    double mins[15], maxs[15];
    auto fill_row = [](const ScenarioResult& r, double out[15]) {
        out[0] = r.overlap_area_ratio;
        out[1] = r.dispute_open_peak_unit;
        out[2] = r.resolution_time_tick;
        out[3] = r.court_case_unit;
        out[4] = r.mediation_success_ratio;
        out[5] = r.boundary_error_ratio;
        out[6] = r.survey_cost_unit;
        out[7] = r.smallholder_filing_ratio;
        out[8] = r.budget_deficit_unit;
        out[9] = r.duplicate_title_unit;
        out[10] = r.owner_loss_unit;
        out[11] = r.backlog_clear_tick;
        out[12] = r.registered_area_total;
        out[13] = r.opened_cases_total;
        out[14] = r.fee_income_total;
    };
    fill_row(results[0], mins);
    fill_row(results[0], maxs);

    double cur[15];
    for (std::size_t idx = 1; idx < results.size(); ++idx) {
        fill_row(results[idx], cur);
        for (int c = 0; c < 15; ++c) {
            if (cur[c] < mins[c]) mins[c] = cur[c];
            if (cur[c] > maxs[c]) maxs[c] = cur[c];
        }
    }
    int const_cols = 0;
    for (int c = 0; c < 15; ++c) {
        if (std::fabs(maxs[c] - mins[c]) < 1e-12) ++const_cols;
    }
    return const_cols;
}

bool validate_trace_records(const std::vector<ScenarioResult>& results, int& total_trace_records) {
    total_trace_records = 0;
    bool ok = true;
    int trace_scenarios = 0;
    for (const auto& r : results) {
        if (r.trace.empty()) continue;
        ++trace_scenarios;
        int prev_tick = -1;
        for (const auto& tr : r.trace) {
            if (tr.tick < prev_tick || tr.tick < 0 || tr.tick >= kTotalTicks) {
                ok = false;
            }
            prev_tick = tr.tick;
            ++total_trace_records;
        }
    }
    return ok && (trace_scenarios > 0);
}

}  // namespace catasto
