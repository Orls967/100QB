#include "model.hpp"

#include <algorithm>
#include <cmath>

namespace catasto {

void SimBuffers::init() {
    pair_buf.init();
    parcels.reserve(256);
    cases.reserve(128);
    active_case_indices.reserve(128);
    trace_buf.reserve(32);
}

ScenarioCoord decode_scenario(int scenario_id) {
    int x = scenario_id;
    ScenarioCoord sc{};
    sc.scenario_id = scenario_id;
    sc.policy = x % kNumPolicies;
    x /= kNumPolicies;
    sc.rule = x % kNumRules;
    x /= kNumRules;
    sc.capacity = x % kNumCapacities;
    x /= kNumCapacities;
    sc.data_quality = x % kNumDataQualities;
    x /= kNumDataQualities;
    sc.claim_regime = x % kNumClaimRegimes;
    x /= kNumClaimRegimes;
    sc.disturbance = x % kNumDisturbances;
    return sc;
}

uint64_t scenario_crn_seed(const ScenarioCoord& sc) {
    // Common Random Numbers: identical seed across policies for same (disturbance, claim, data, capacity, rule)
    uint64_t base = 0x517cc1b727220a95ULL;
    base ^= static_cast<uint64_t>(sc.disturbance + 1) * 0x9e3779b97f4a7c15ULL;
    base ^= static_cast<uint64_t>(sc.claim_regime + 1) * 0xbf58476d1ce4e5b9ULL;
    base ^= static_cast<uint64_t>(sc.data_quality + 1) * 0x94d049bb133111ebULL;
    base ^= static_cast<uint64_t>(sc.capacity + 1) * 0x2545f4914f6cdd1dULL;
    base ^= static_cast<uint64_t>(sc.rule + 1) * 0x369dea0f31a53f85ULL;
    return base;
}

ScenarioResult simulate_scenario(
    const CadastralRegistry& reg,
    const EntitySoA& soa,
    SimBuffers& bufs,
    int scenario_id,
    bool collect_trace,
    bool placebo_zero_label,
    bool pol2_pol6_interaction,
    int single_eco_filter) {
    ScenarioCoord sc = decode_scenario(scenario_id);
    if (placebo_zero_label) {
        sc.policy = 0;  // zero-label path for bit-identical placebo control
    }

    Xoshiro256PP rng(scenario_crn_seed(sc));

    static constexpr int kCapSurveyors[4] = {8, 12, 16, 22};
    static constexpr int kCapMediators[4] = {6, 9, 12, 16};
    static constexpr int kCapCourts[4] = {4, 6, 9, 12};
    static constexpr int64_t kCapBudget[4] = {18000, 26000, 36000, 48000};

    int cap_idx = sc.capacity;
    int64_t init_budget = kCapBudget[cap_idx];
    if (sc.policy == 8) {
        init_budget = static_cast<int64_t>(std::llround(static_cast<double>(init_budget) * 0.94));
    }

    AreaLedger area_ledger{};
    CaseLedger case_ledger{};
    BudgetLedger budget_ledger{};
    init_budget_ledger(budget_ledger, init_budget);

    bufs.parcels.clear();
    bufs.cases.clear();
    bufs.active_case_indices.clear();
    bufs.trace_buf.clear();

    int64_t duplicate_titles = 0;
    int64_t owner_loss_total = 0;
    int64_t resolution_ticks_acc = 0;
    int64_t resolved_count_acc = 0;
    int64_t peak_open_cases = 0;
    int64_t smallholder_count = 0;
    int64_t total_parcels = 0;
    int64_t total_overlap_area = 0;
    double err_sum = 0.0;
    double open_err_sum = 0.0;
    int open_err_cnt = 0;
    double fc_err_sum = 0.0;
    int fc_err_cnt = 0;
    int last_backlog_tick = 0;

    // 3 seasons * 210 ticks = 630 ticks; step in blocks of 35 ticks (18 steps)
    // while tracking exact tick indices 0..629 for trace and timing.
    const int step_ticks = 35;
    for (int step = 0; step < 18; ++step) {
        int tick = step * step_ticks;
        int season = step / 6;

        bool active_subsidence = (sc.disturbance == 1 && tick >= 70 && tick < 110);
        bool active_flood = ((sc.disturbance == 2 || sc.disturbance == 9) && tick >= 140 && tick < 175);
        bool active_mass_drive = (sc.disturbance == 3 && tick >= 210 && tick < 240);
        bool active_inherit = (sc.disturbance == 4 && tick >= 280 && tick < 310);
        bool active_concession = (sc.disturbance == 5 && tick >= 350 && tick < 385);
        bool active_strike = (sc.disturbance == 6 && tick >= 420 && tick < 450);
        bool active_glitch = (sc.disturbance == 7 && tick >= 105 && tick < 145);
        bool active_court_backlog = ((sc.disturbance == 8 || sc.disturbance == 9) && tick < 210);

        double arr_rate = 1.6;
        double small_boost = 0.0;
        double corp_mult = 1.0;

        switch (sc.claim_regime) {
            case 0: arr_rate = 1.4; break;
            case 1: arr_rate = 2.6; break;
            case 2: arr_rate = (step % 6 == 1 || step % 6 == 2) ? 3.8 : 1.7; break;
            case 3: arr_rate = 2.4; small_boost = 0.25; break;
            case 4: arr_rate = 2.2; corp_mult = 1.7; break;
            case 5: arr_rate = 2.0 + (rng.uniform_u01() < 0.12 ? rng.lomax(2.5, 1.8) : 0.0); break;
            case 6: arr_rate = 2.1 + 0.7 * std::sin(static_cast<double>(tick) * 6.283185307179586 / 7.0); break;
            case 7: arr_rate = 1.6 * (1.0 + 0.0012 * static_cast<double>(tick)); break;
            case 8: arr_rate = 3.1; break;
            default: break;
        }

        if (active_mass_drive) arr_rate *= 1.65;
        if (active_inherit) small_boost += 0.40;
        if (sc.policy == 5) small_boost += 0.22;
        if (active_strike) arr_rate *= 0.55;

        int n_arrivals = std::max(1, std::min(12, rng.poisson(arr_rate)));
        int max_surv = kCapSurveyors[cap_idx];
        if (active_strike) max_surv = std::max(2, max_surv / 2);
        n_arrivals = std::min(n_arrivals, max_surv);

        int64_t tick_fee = 0;
        int64_t tick_surv_cost = 0;
        int64_t tick_med_cost = 0;
        int64_t tick_court_cost = 0;
        int64_t tick_admin_cost = 12 + (sc.policy == 7 && season == 0 ? 18 : 0);

        for (int a = 0; a < n_arrivals; ++a) {
            int eco_id = (single_eco_filter >= 0) ? single_eco_filter
                                                 : static_cast<int>(rng.next() % static_cast<uint64_t>(kNumEcosystems));
            int cluster_id = static_cast<int>((static_cast<uint64_t>(eco_id) * 7ULL + static_cast<uint64_t>(a + step)) % kNumClusters);
            const EcosystemSpec& eco = reg.ecosystems[eco_id];

            ParcelParams pp{};
            pp.arrival_mult = arr_rate;
            pp.smallholder_share_boost = small_boost;
            pp.corp_area_mult = corp_mult;
            pp.policy_id = sc.policy;
            pp.data_quality_id = sc.data_quality;
            pp.disturbance_id = active_glitch ? 7 : sc.disturbance;

            int64_t scost = 0;
            int64_t finc = 0;
            ParcelRecord pr = register_parcel(
                static_cast<int>(bufs.parcels.size()),
                eco,
                cluster_id,
                pp,
                rng,
                area_ledger,
                scost,
                finc,
                duplicate_titles);

            tick_surv_cost += scost;
            tick_fee += finc;
            if (pr.is_smallholder) smallholder_count += 1;
            total_parcels += 1;

            BoundaryContext bc{};
            bc.policy_id = sc.policy;
            bc.data_quality_id = sc.data_quality;
            bc.disturbance_id = sc.disturbance;
            bc.tick = tick;
            bc.active_subsidence = active_subsidence;
            bc.active_flood = active_flood;
            bc.active_concession = active_concession;

            bool opened = detect_overlap(pr, eco, bc, rng, area_ledger);
            err_sum += pr.boundary_error;
            if (pr.terrain == TerrainKind::OpenRural || pr.terrain == TerrainKind::OpenUrban) {
                open_err_sum += pr.boundary_error;
                open_err_cnt += 1;
            } else if (pr.terrain == TerrainKind::CanopyForest || pr.terrain == TerrainKind::TideCoastal) {
                fc_err_sum += pr.boundary_error;
                fc_err_cnt += 1;
            }
            total_overlap_area += pr.overlap_area_unit;

            int pidx = static_cast<int>(bufs.parcels.size());
            bufs.parcels.push_back(pr);

            if (opened) {
                CaseRecord cr{};
                cr.case_id = static_cast<int>(bufs.cases.size());
                cr.parcel_idx = pidx;
                cr.opened_tick = tick;
                cr.area_unit = pr.area_unit;
                cr.overlap_ratio = pr.overlap_ratio;
                cr.is_smallholder = pr.is_smallholder;
                cr.in_mediation = true;
                cr.in_court = false;
                cr.closed = false;
                cr.estimated_cost = static_cast<int64_t>(20 + 0.1 * static_cast<double>(pr.area_unit));
                cr.owner_loss = 0;
                int cidx = static_cast<int>(bufs.cases.size());
                bufs.cases.push_back(cr);
                bufs.active_case_indices.push_back(cidx);

                case_ledger.opened_case_unit += 1;
                case_ledger.pending_final_case_unit += 1;
            }
        }

        // Prioritize active cases according to rule_id
        std::sort(bufs.active_case_indices.begin(), bufs.active_case_indices.end(), [&](int ia, int ib) {
            return compute_priority_score(bufs.cases[ia], sc.rule, tick) >
                   compute_priority_score(bufs.cases[ib], sc.rule, tick);
        });

        int med_slots = kCapMediators[cap_idx];
        int court_slots = kCapCourts[cap_idx];
        if (active_court_backlog) court_slots = std::max(1, court_slots / 2);
        if (pol2_pol6_interaction) {
            med_slots += 2;
        }

        DisputeContext dctx{};
        dctx.rule_id = sc.rule;
        dctx.policy_id = sc.policy;
        dctx.mediator_slots = med_slots;
        dctx.court_slots = court_slots;
        dctx.tick = tick;

        int med_used = 0;
        int court_used = 0;
        for (int cidx : bufs.active_case_indices) {
            CaseRecord& c = bufs.cases[cidx];
            if (c.closed) continue;
            ParcelRecord& pr = bufs.parcels[c.parcel_idx];
            const EcosystemSpec& eco = reg.ecosystems[pr.eco_id];

            if (c.in_mediation && med_used < med_slots) {
                open_and_mediate_dispute(
                    c, pr, eco, dctx, rng, case_ledger, area_ledger,
                    tick_med_cost, resolution_ticks_acc, resolved_count_acc);
                ++med_used;
            } else if (c.in_court && court_used < court_slots) {
                escalate_to_court(
                    c, pr, dctx, rng, case_ledger, area_ledger,
                    tick_court_cost, owner_loss_total, resolution_ticks_acc, resolved_count_acc);
                ++court_used;
            }
        }

        bufs.active_case_indices.erase(
            std::remove_if(bufs.active_case_indices.begin(), bufs.active_case_indices.end(),
                           [&](int idx) { return bufs.cases[idx].closed; }),
            bufs.active_case_indices.end());

        if (case_ledger.pending_final_case_unit > peak_open_cases) {
            peak_open_cases = case_ledger.pending_final_case_unit;
        }
        if (case_ledger.pending_final_case_unit > 0) {
            last_backlog_tick = tick + step_ticks;
        }

        apply_tick_budget_flows(budget_ledger, tick_fee, tick_surv_cost, tick_med_cost, tick_court_cost, tick_admin_cost);

        if (collect_trace) {
            TraceRecord tr{};
            tr.scenario_id = scenario_id;
            tr.tick = tick;
            tr.season = season;
            tr.registered_area = area_ledger.registered_area_unit;
            tr.disputed_open_area = area_ledger.disputed_open_area_unit;
            tr.opened_cases = case_ledger.opened_case_unit;
            tr.pending_cases = case_ledger.pending_final_case_unit;
            tr.court_cases = case_ledger.court_resolved_case_unit;
            tr.final_budget = budget_ledger.final_budget_unit;
            tr.overlap_ratio = area_ledger.registered_area_unit > 0
                                   ? static_cast<double>(total_overlap_area) / static_cast<double>(area_ledger.registered_area_unit)
                                   : 0.0;
            tr.boundary_error = total_parcels > 0 ? err_sum / static_cast<double>(total_parcels) : 0.0;
            bufs.trace_buf.push_back(tr);
        }
    }

    double overlap_scale = area_ledger.registered_area_unit > 0
                               ? static_cast<double>(total_overlap_area) / static_cast<double>(area_ledger.registered_area_unit)
                               : 0.05;
    PairAuditResult pa = evaluate_all_pairs(soa, bufs.pair_buf, static_cast<uint32_t>(scenario_id), overlap_scale);

    ScenarioResult out{};
    out.coord = sc;
    out.overlap_area_ratio = area_ledger.registered_area_unit > 0
                                 ? static_cast<double>(total_overlap_area) / static_cast<double>(area_ledger.registered_area_unit)
                                 : 0.0;
    out.dispute_open_peak_unit = static_cast<double>(peak_open_cases);
    out.resolution_time_tick = resolved_count_acc > 0
                                   ? static_cast<double>(resolution_ticks_acc) / static_cast<double>(resolved_count_acc)
                                   : 0.0;
    out.court_case_unit = static_cast<double>(case_ledger.court_resolved_case_unit);
    int64_t total_closed_med_court = case_ledger.mediated_resolved_case_unit + case_ledger.court_resolved_case_unit;
    out.mediation_success_ratio = total_closed_med_court > 0
                                      ? static_cast<double>(case_ledger.mediated_resolved_case_unit) / static_cast<double>(total_closed_med_court)
                                      : 0.0;
    out.boundary_error_ratio = total_parcels > 0 ? err_sum / static_cast<double>(total_parcels) : 0.0;
    out.open_terrain_error_ratio = open_err_cnt > 0 ? open_err_sum / static_cast<double>(open_err_cnt) : out.boundary_error_ratio;
    out.forest_coastal_error_ratio = fc_err_cnt > 0 ? fc_err_sum / static_cast<double>(fc_err_cnt) : out.boundary_error_ratio;
    out.survey_cost_unit = static_cast<double>(budget_ledger.survey_cost_unit);
    out.smallholder_filing_ratio = total_parcels > 0
                                       ? static_cast<double>(smallholder_count) / static_cast<double>(total_parcels)
                                       : 0.0;
    out.budget_deficit_unit = static_cast<double>(budget_ledger.deficit_unit());
    out.duplicate_title_unit = static_cast<double>(duplicate_titles);
    out.owner_loss_unit = static_cast<double>(owner_loss_total);
    out.backlog_clear_tick = static_cast<double>(last_backlog_tick);
    out.registered_area_total = static_cast<double>(area_ledger.registered_area_unit);
    out.opened_cases_total = static_cast<double>(case_ledger.opened_case_unit);
    out.fee_income_total = static_cast<double>(budget_ledger.fee_income_unit);

    out.area_ledger_residual = area_ledger.residual();
    out.case_ledger_residual = case_ledger.residual();
    out.budget_ledger_residual = budget_ledger.residual();

    out.expected_pairs = pa.expected_pairs;
    out.observed_pairs = pa.observed_pairs;
    out.missing_pairs = pa.missing_pairs;
    out.self_pairs = pa.self_pairs;
    out.mean_pair_score = pa.mean_pair_score;
    out.std_pair_score = pa.std_pair_score;

    if (collect_trace) {
        out.trace = bufs.trace_buf;
    }

    return out;
}

}  // namespace catasto
