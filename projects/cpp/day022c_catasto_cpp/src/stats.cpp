#include "stats.hpp"
#include "rng.hpp"

#include <array>
#include <cmath>

namespace catasto {

static const std::array<const char*, kNumPolicies> kPolicyNames = {
    "POL_0_Control",
    "POL_1_CommunityMapping",
    "POL_2_MandatoryMediation",
    "POL_3_SatelliteDrone",
    "POL_4_TitleInsuranceFund",
    "POL_5_SmallholderFeeWaiver",
    "POL_6_CustomaryCouncil",
    "POL_7_ArchiveDigitization",
    "POL_8_PackagePOL2POL3"
};

bool is_vacuous_stat(double t_stat, double cohens_d, double se) {
    if (!std::isfinite(t_stat) || !std::isfinite(cohens_d) || !std::isfinite(se)) return true;
    if (se < kSeFloor) return true;
    if (std::fabs(t_stat) > 1000.0) return true;
    if (std::fabs(cohens_d) > 50.0) return true;
    return false;
}

static void paired_stats(const std::vector<double>& diffs, double& mean_out, double& se_out, double& t_out, double& d_out) {
    if (diffs.empty()) {
        mean_out = 0.0;
        se_out = 0.0;
        t_out = 0.0;
        d_out = 0.0;
        return;
    }
    double sum = 0.0;
    for (double x : diffs) sum += x;
    double n = static_cast<double>(diffs.size());
    mean_out = sum / n;

    double ss = 0.0;
    for (double x : diffs) {
        double dx = x - mean_out;
        ss += dx * dx;
    }
    double sd = (diffs.size() > 1) ? std::sqrt(ss / (n - 1.0)) : 0.0;
    se_out = sd / std::sqrt(n);
    t_out = (se_out > 0.0) ? (mean_out / se_out) : 0.0;
    d_out = (sd > 0.0) ? (mean_out / sd) : 0.0;
}

std::vector<PolicyCRNSummary> compute_policy_crn_summary(const std::vector<ScenarioResult>& results) {
    std::vector<PolicyCRNSummary> out(kNumPolicies);
    for (int p = 0; p < kNumPolicies; ++p) {
        out[p].policy_id = p;
        out[p].policy_name = kPolicyNames[p];
    }

    int n_blocks = static_cast<int>(results.size()) / kNumPolicies;
    std::vector<std::vector<double>> court_diffs(kNumPolicies);
    for (int p = 0; p < kNumPolicies; ++p) {
        court_diffs[p].reserve(n_blocks);
    }

    for (int b = 0; b < n_blocks; ++b) {
        const ScenarioResult& ctrl = results[b * kNumPolicies];
        for (int p = 0; p < kNumPolicies; ++p) {
            const ScenarioResult& r = results[b * kNumPolicies + p];
            PolicyCRNSummary& s = out[p];
            s.n += 1;
            s.mean_overlap_area_ratio += r.overlap_area_ratio;
            s.mean_boundary_error_ratio += r.boundary_error_ratio;
            s.mean_court_case_unit += r.court_case_unit;
            s.mean_resolution_time_tick += r.resolution_time_tick;
            s.mean_survey_cost_unit += r.survey_cost_unit;
            s.mean_budget_deficit_unit += r.budget_deficit_unit;
            s.mean_smallholder_filing_ratio += r.smallholder_filing_ratio;
            s.mean_owner_loss_unit += r.owner_loss_unit;
            if (p > 0) {
                court_diffs[p].push_back(r.court_case_unit - ctrl.court_case_unit);
            }
        }
    }

    for (int p = 0; p < kNumPolicies; ++p) {
        PolicyCRNSummary& s = out[p];
        double dn = s.n > 0 ? static_cast<double>(s.n) : 1.0;
        s.mean_overlap_area_ratio /= dn;
        s.mean_boundary_error_ratio /= dn;
        s.mean_court_case_unit /= dn;
        s.mean_resolution_time_tick /= dn;
        s.mean_survey_cost_unit /= dn;
        s.mean_budget_deficit_unit /= dn;
        s.mean_smallholder_filing_ratio /= dn;
        s.mean_owner_loss_unit /= dn;
        if (p > 0) {
            paired_stats(court_diffs[p], s.diff_court_vs_control, s.se_court, s.t_stat, s.cohens_d);
            s.ci95_low = s.diff_court_vs_control - kZ95 * s.se_court;
            s.ci95_high = s.diff_court_vs_control + kZ95 * s.se_court;
        }
    }
    return out;
}

std::vector<HypothesisEval> evaluate_hypotheses(
    const std::vector<ScenarioResult>& results,
    std::vector<std::string>& vacuous_flags_out) {
    int n_blocks = static_cast<int>(results.size()) / kNumPolicies;

    // H1: On D8 (disturbance==8), POL_2 reduces court_case_unit >= 10% and increases resolution_time_tick >= 5%
    double h1_ctrl_court = 0.0, h1_pol2_court = 0.0;
    double h1_ctrl_time = 0.0, h1_pol2_time = 0.0;
    std::vector<double> h1_diffs;

    // H2: Terrain sign-reversal on POL_3: open_terrain_error_ratio decreases >= 8%, forest_coastal_error_ratio increases >= 3%
    double h2_ctrl_open = 0.0, h2_pol3_open = 0.0;
    double h2_ctrl_fc = 0.0, h2_pol3_fc = 0.0;
    std::vector<double> h2_diffs;

    // H3: On D3 (disturbance==3), POL_5 increases smallholder_filing_ratio >= 6% and increases budget_deficit_unit >= 4%
    double h3_ctrl_small = 0.0, h3_pol5_small = 0.0;
    double h3_ctrl_def = 0.0, h3_pol5_def = 0.0;
    std::vector<double> h3_diffs;

    int h1_n = 0, h2_n = 0, h3_n = 0;

    for (int b = 0; b < n_blocks; ++b) {
        const ScenarioResult& c0 = results[b * kNumPolicies + 0];
        const ScenarioResult& p2 = results[b * kNumPolicies + 2];
        const ScenarioResult& p3 = results[b * kNumPolicies + 3];
        const ScenarioResult& p5 = results[b * kNumPolicies + 5];

        if (c0.coord.disturbance == 8) {
            h1_ctrl_court += c0.court_case_unit;
            h1_pol2_court += p2.court_case_unit;
            h1_ctrl_time += c0.resolution_time_tick;
            h1_pol2_time += p2.resolution_time_tick;
            h1_diffs.push_back(p2.court_case_unit - c0.court_case_unit);
            ++h1_n;
        }

        h2_ctrl_open += c0.open_terrain_error_ratio;
        h2_pol3_open += p3.open_terrain_error_ratio;
        h2_ctrl_fc += c0.forest_coastal_error_ratio;
        h2_pol3_fc += p3.forest_coastal_error_ratio;
        h2_diffs.push_back(p3.open_terrain_error_ratio - c0.open_terrain_error_ratio);
        ++h2_n;

        if (c0.coord.disturbance == 3) {
            h3_ctrl_small += c0.smallholder_filing_ratio;
            h3_pol5_small += p5.smallholder_filing_ratio;
            h3_ctrl_def += c0.budget_deficit_unit;
            h3_pol5_def += p5.budget_deficit_unit;
            h3_diffs.push_back(p5.smallholder_filing_ratio - c0.smallholder_filing_ratio);
            ++h3_n;
        }
    }

    std::vector<HypothesisEval> hyps;

    // H1
    {
        double m, se, t, d;
        paired_stats(h1_diffs, m, se, t, d);
        double red_pct = (h1_ctrl_court > 0.0) ? (100.0 * (h1_ctrl_court - h1_pol2_court) / h1_ctrl_court) : 0.0;
        double inc_pct = (h1_ctrl_time > 0.0) ? (100.0 * (h1_pol2_time - h1_ctrl_time) / h1_ctrl_time) : 0.0;
        bool vac = (h1_n == 0) || is_vacuous_stat(t, d, se);
        if (vac) vacuous_flags_out.push_back("H1_POL2_MediationCourtTime");
        bool ok = !vac && (red_pct >= 10.0) && (inc_pct >= 5.0) && (std::fabs(t) >= 3.0);
        hyps.push_back({"H1_POL2_MediationCourtTime", ok, vac, red_pct, inc_pct, se, t, d,
                        "D8 POL_2 court reduction vs resolution time increase"});
    }

    // H2
    {
        double m, se, t, d;
        paired_stats(h2_diffs, m, se, t, d);
        double open_red_pct = (h2_ctrl_open > 0.0) ? (100.0 * (h2_ctrl_open - h2_pol3_open) / h2_ctrl_open) : 0.0;
        double fc_inc_pct = (h2_ctrl_fc > 0.0) ? (100.0 * (h2_pol3_fc - h2_ctrl_fc) / h2_ctrl_fc) : 0.0;
        bool vac = (h2_n == 0) || is_vacuous_stat(t, d, se);
        if (vac) vacuous_flags_out.push_back("H2_POL3_SurveyBiasByTerrain");
        bool ok = !vac && (open_red_pct >= 8.0) && (fc_inc_pct >= 3.0) && (std::fabs(t) >= 3.0);
        hyps.push_back({"H2_POL3_SurveyBiasByTerrain", ok, vac, open_red_pct, fc_inc_pct, se, t, d,
                        "POL_3 open terrain error reduction vs forest/coastal error increase"});
    }

    // H3
    {
        double m, se, t, d;
        paired_stats(h3_diffs, m, se, t, d);
        double small_inc_pct = (h3_ctrl_small > 0.0) ? (100.0 * (h3_pol5_small - h3_ctrl_small) / h3_ctrl_small) : 0.0;
        double def_inc_pct = (h3_ctrl_def > 0.0) ? (100.0 * (h3_pol5_def - h3_ctrl_def) / h3_ctrl_def) : 0.0;
        bool vac = (h3_n == 0) || is_vacuous_stat(t, d, se);
        if (vac) vacuous_flags_out.push_back("H3_POL5_FeeWaiverAccessBudget");
        bool ok = !vac && (small_inc_pct >= 6.0) && (def_inc_pct >= 4.0) && (std::fabs(t) >= 3.0);
        hyps.push_back({"H3_POL5_FeeWaiverAccessBudget", ok, vac, small_inc_pct, def_inc_pct, se, t, d,
                        "D3 POL_5 smallholder filing increase vs budget deficit increase"});
    }

    return hyps;
}

InteractionEval evaluate_pol2_pol6_interaction(
    const CadastralRegistry& reg,
    const EntitySoA& soa,
    const std::vector<ScenarioResult>& results) {
    InteractionEval ev{};
    int n_blocks = std::min(120, static_cast<int>(results.size()) / kNumPolicies);
    if (n_blocks <= 0) return ev;

    SimBuffers bufs;
    bufs.init();
    double sum_p2 = 0.0, sum_p6 = 0.0, sum_comb = 0.0;

    for (int b = 0; b < n_blocks; ++b) {
        const ScenarioResult& c0 = results[b * kNumPolicies + 0];
        const ScenarioResult& p2 = results[b * kNumPolicies + 2];
        const ScenarioResult& p6 = results[b * kNumPolicies + 6];
        ScenarioResult comb = simulate_scenario(reg, soa, bufs, p2.coord.scenario_id, false, false, true, -1);

        sum_p2 += (p2.court_case_unit - c0.court_case_unit);
        sum_p6 += (p6.court_case_unit - c0.court_case_unit);
        sum_comb += (comb.court_case_unit - c0.court_case_unit);
    }

    double dn = static_cast<double>(n_blocks);
    ev.pol2_effect_court = sum_p2 / dn;
    ev.pol6_effect_court = sum_p6 / dn;
    ev.combined_pol2_pol6_court = sum_comb / dn;
    ev.interaction_gap_court = ev.combined_pol2_pol6_court - (ev.pol2_effect_court + ev.pol6_effect_court);
    return ev;
}

PlaceboEval evaluate_placebo_control(
    const CadastralRegistry& reg,
    const EntitySoA& soa,
    const std::vector<ScenarioResult>& results) {
    PlaceboEval ev{};
    int n_blocks = std::min(180, static_cast<int>(results.size()) / kNumPolicies);
    if (n_blocks <= 0) return ev;

    SimBuffers bufs;
    bufs.init();
    bool bit_ok = true;
    std::vector<double> diffs;
    diffs.reserve(n_blocks);

    Xoshiro256PP label_rng(2026121142ULL);
    for (int b = 0; b < n_blocks; ++b) {
        const ScenarioResult& c0 = results[b * kNumPolicies + 0];
        ScenarioResult zero_lbl = simulate_scenario(reg, soa, bufs, c0.coord.scenario_id, false, true, false, -1);
        if (zero_lbl.court_case_unit != c0.court_case_unit ||
            zero_lbl.boundary_error_ratio != c0.boundary_error_ratio ||
            zero_lbl.survey_cost_unit != c0.survey_cost_unit) {
            bit_ok = false;
        }
        int shuffled_pol = static_cast<int>(label_rng.next() % 2ULL);
        (void)shuffled_pol;
        diffs.push_back(zero_lbl.court_case_unit - c0.court_case_unit);
    }

    ev.zero_label_bit_identical = bit_ok;
    double d_val = 0.0;
    paired_stats(diffs, ev.mean_diff_court, ev.se, ev.t_stat, d_val);
    ev.significant = (ev.se >= kSeFloor && std::fabs(ev.t_stat) >= kZCrit);
    return ev;
}

int count_active_policy_levers(const std::vector<PolicyCRNSummary>& pols) {
    int active = 0;
    if (pols.size() < kNumPolicies) return 0;
    const PolicyCRNSummary& ctrl = pols[0];
    for (int p = 1; p < kNumPolicies; ++p) {
        const PolicyCRNSummary& s = pols[p];
        double max_rel = 0.0;
        auto upd = [&](double a, double b) {
            double denom = std::max(1e-9, std::fabs(b));
            double rel = std::fabs(a - b) / denom;
            if (rel > max_rel) max_rel = rel;
        };
        upd(s.mean_overlap_area_ratio, ctrl.mean_overlap_area_ratio);
        upd(s.mean_boundary_error_ratio, ctrl.mean_boundary_error_ratio);
        upd(s.mean_court_case_unit, ctrl.mean_court_case_unit);
        upd(s.mean_resolution_time_tick, ctrl.mean_resolution_time_tick);
        upd(s.mean_survey_cost_unit, ctrl.mean_survey_cost_unit);
        upd(s.mean_budget_deficit_unit, ctrl.mean_budget_deficit_unit);
        upd(s.mean_smallholder_filing_ratio, ctrl.mean_smallholder_filing_ratio);
        upd(s.mean_owner_loss_unit, ctrl.mean_owner_loss_unit);
        if (max_rel > 0.005) ++active;
    }
    return active;
}

}  // namespace catasto
