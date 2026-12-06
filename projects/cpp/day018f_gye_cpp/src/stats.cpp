#include "stats.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace gye {

namespace {

struct Accum {
    std::size_t n = 0;
    double mean = 0.0;
    double m2 = 0.0;

    void push(double x) {
        ++n;
        const double d = x - mean;
        mean += d / static_cast<double>(n);
        const double d2 = x - mean;
        m2 += d * d2;
    }

    double variance() const {
        return (n > 1) ? (m2 / static_cast<double>(n - 1)) : 0.0;
    }
};

MetricContrast compute_contrast(
    const std::string& metric_name,
    const std::vector<double>& ctrl,
    const std::vector<double>& treat,
    bool expect_decrease,
    double min_abs_pct) {
    Accum ac, at;
    for (double x : ctrl) ac.push(x);
    for (double x : treat) at.push(x);

    MetricContrast mc;
    mc.metric_name = metric_name;
    mc.n_ctrl = ac.n;
    mc.n_treat = at.n;
    mc.mean_ctrl = ac.mean;
    mc.mean_treat = at.mean;
    mc.abs_diff = at.mean - ac.mean;
    mc.rel_pct = (std::abs(ac.mean) > 1e-12) ? (100.0 * mc.abs_diff / std::abs(ac.mean)) : 0.0;

    const double vc = ac.variance();
    const double vt = at.variance();
    const double se = std::sqrt(vc / std::max<std::size_t>(1, ac.n) + vt / std::max<std::size_t>(1, at.n));
    mc.se_diff = se;
    mc.welch_t = (se > 1e-12) ? (mc.abs_diff / se) : 0.0;
    const double pooled_sd = std::sqrt(0.5 * (vc + vt));
    mc.cohen_d = (pooled_sd > 1e-12) ? (mc.abs_diff / pooled_sd) : 0.0;

    const double se_pct = (std::abs(ac.mean) > 1e-12) ? (100.0 * se / std::abs(ac.mean)) : 0.0;
    mc.ci95_low_pct = mc.rel_pct - 1.96 * se_pct;
    mc.ci95_high_pct = mc.rel_pct + 1.96 * se_pct;

    mc.hampa_flag = (se < 1e-6) || (std::abs(mc.welch_t) > 1e3) || (std::abs(mc.cohen_d) > 50.0);
    if (expect_decrease) {
        mc.passed_threshold = (!mc.hampa_flag) && (mc.rel_pct <= -min_abs_pct);
    } else {
        mc.passed_threshold = (!mc.hampa_flag) && (mc.rel_pct >= min_abs_pct);
    }
    return mc;
}

} // namespace

AllStatsReport compute_stats_report(const std::vector<ScenarioResult>& results) {
    AllStatsReport rep;
    if (results.empty()) return rep;

    std::array<double, NUM_POLICIES> sum_claims{};
    std::array<double, NUM_POLICIES> sum_res{};
    std::array<double, NUM_POLICIES> sum_depl{};
    std::array<double, NUM_POLICIES> sum_reins_p{};
    std::array<double, NUM_POLICIES> sum_denied{};
    std::array<double, NUM_POLICIES> sum_exit{};
    std::array<double, NUM_POLICIES> sum_basis{};
    std::array<double, NUM_POLICIES> sum_delay{};
    std::array<double, NUM_POLICIES> sum_solv{};
    std::array<double, NUM_POLICIES> sum_corr{};
    std::array<double, NUM_POLICIES> sum_ret{};
    std::array<double, NUM_POLICIES> sum_rec{};
    std::array<std::size_t, NUM_POLICIES> counts{};

    std::vector<double> h1_c_depl, h1_t_depl, h1_c_rp, h1_t_rp;
    std::vector<double> h2_c_del, h2_t_del, h2_c_bas, h2_t_bas;
    std::vector<double> h3_c_clm, h3_t_clm, h3_c_ext, h3_t_ext;

    // Track min/max of 12 metric columns to detect constant_columns
    std::array<double, 12> mins{}, maxs{};
    mins.fill(std::numeric_limits<double>::infinity());
    maxs.fill(-std::numeric_limits<double>::infinity());

    double obs_sum = 0.0, miss_sum = 0.0, self_sum = 0.0;
    double max_res = 0.0;
    bool all_fin = true;

    for (const auto& r : results) {
        const std::size_t p = r.pol % NUM_POLICIES;
        counts[p] += 1;

        const double vals[12] = {
            static_cast<double>(r.claims_paid_fund_unit),
            static_cast<double>(r.final_reserve_fund_unit),
            static_cast<double>(r.reserve_depletion_unit),
            static_cast<double>(r.reinsurance_premium_paid_fund_unit),
            static_cast<double>(r.denied_claim_unit),
            static_cast<double>(r.member_exit_unit),
            static_cast<double>(r.basis_risk_gap_unit),
            r.median_payout_delay_tick,
            r.solvency_ratio,
            r.loss_correlation_index,
            r.insured_value_retention_ratio,
            r.median_recovery_tick
        };
        for (std::size_t k = 0; k < 12; ++k) {
            if (!std::isfinite(vals[k])) all_fin = false;
            if (vals[k] < mins[k]) mins[k] = vals[k];
            if (vals[k] > maxs[k]) maxs[k] = vals[k];
        }

        sum_claims[p] += vals[0];
        sum_res[p] += vals[1];
        sum_depl[p] += vals[2];
        sum_reins_p[p] += vals[3];
        sum_denied[p] += vals[4];
        sum_exit[p] += vals[5];
        sum_basis[p] += vals[6];
        sum_delay[p] += vals[7];
        sum_solv[p] += vals[8];
        sum_corr[p] += vals[9];
        sum_ret[p] += vals[10];
        sum_rec[p] += vals[11];

        obs_sum += static_cast<double>(r.observed_pairs);
        miss_sum += static_cast<double>(r.missing_pairs);
        self_sum += static_cast<double>(r.self_pairs);
        if (static_cast<double>(r.max_ledger_residual) > max_res) {
            max_res = static_cast<double>(r.max_ledger_residual);
        }

        if (r.disruption == 1) {
            if (p == 0) {
                h1_c_depl.push_back(vals[2]);
                h1_c_rp.push_back(vals[3]);
            } else if (p == 2) {
                h1_t_depl.push_back(vals[2]);
                h1_t_rp.push_back(vals[3]);
            }
        }
        if (p == 0) {
            h2_c_del.push_back(vals[7]);
            h2_c_bas.push_back(vals[6]);
        } else if (p == 3) {
            h2_t_del.push_back(vals[7]);
            h2_t_bas.push_back(vals[6]);
        }
        if (r.disruption == 5) {
            if (p == 0) {
                h3_c_clm.push_back(vals[0]);
                h3_c_ext.push_back(vals[5]);
            } else if (p == 4) {
                h3_t_clm.push_back(vals[0]);
                h3_t_ext.push_back(vals[5]);
            }
        }
    }

    std::size_t const_cols = 0;
    for (std::size_t k = 0; k < 12; ++k) {
        if (std::abs(maxs[k] - mins[k]) <= 1e-12) ++const_cols;
    }

    for (std::size_t p = 0; p < NUM_POLICIES; ++p) {
        const double d = static_cast<double>(std::max<std::size_t>(1, counts[p]));
        rep.policy_crn[p] = {
            p, counts[p],
            sum_claims[p] / d, sum_res[p] / d, sum_depl[p] / d,
            sum_reins_p[p] / d, sum_denied[p] / d, sum_exit[p] / d,
            sum_basis[p] / d, sum_delay[p] / d, sum_solv[p] / d,
            sum_corr[p] / d, sum_ret[p] / d, sum_rec[p] / d
        };
    }

    rep.hypotheses[0].id = "H1_POL2_ReinsuranceCost";
    rep.hypotheses[0].scope = "D1_RegionalDrought: POL_2 vs POL_0";
    rep.hypotheses[0].primary = compute_contrast("reserve_depletion_unit", h1_c_depl, h1_t_depl, true, 5.0);
    rep.hypotheses[0].secondary = compute_contrast("reinsurance_premium_paid_fund_unit", h1_c_rp, h1_t_rp, false, 3.0);
    rep.hypotheses[0].corroborated = rep.hypotheses[0].primary.passed_threshold && rep.hypotheses[0].secondary.passed_threshold;

    rep.hypotheses[1].id = "H2_POL3_IndexBasisRisk";
    rep.hypotheses[1].scope = "All_Scenarios: POL_3 vs POL_0";
    rep.hypotheses[1].primary = compute_contrast("median_payout_delay_tick", h2_c_del, h2_t_del, true, 5.0);
    rep.hypotheses[1].secondary = compute_contrast("basis_risk_gap_unit", h2_c_bas, h2_t_bas, false, 3.0);
    rep.hypotheses[1].corroborated = rep.hypotheses[1].primary.passed_threshold && rep.hypotheses[1].secondary.passed_threshold;

    rep.hypotheses[2].id = "H3_POL4_DeductibleExit";
    rep.hypotheses[2].scope = "D5_MemberExit: POL_4 vs POL_0";
    rep.hypotheses[2].primary = compute_contrast("claims_paid_fund_unit", h3_c_clm, h3_t_clm, true, 5.0);
    rep.hypotheses[2].secondary = compute_contrast("member_exit_unit", h3_c_ext, h3_t_ext, false, 3.0);
    rep.hypotheses[2].corroborated = rep.hypotheses[2].primary.passed_threshold && rep.hypotheses[2].secondary.passed_threshold;

    rep.interaction.id = "POL_2_x_POL_6_Substitutability";
    rep.interaction.pol0_reserve_depl = rep.policy_crn[0].reserve_depletion_unit;
    rep.interaction.pol2_reserve_depl = rep.policy_crn[2].reserve_depletion_unit;
    rep.interaction.pol6_reserve_depl = rep.policy_crn[6].reserve_depletion_unit;
    rep.interaction.pol8_reserve_depl = rep.policy_crn[8].reserve_depletion_unit;
    const double eff2 = rep.interaction.pol0_reserve_depl - rep.interaction.pol2_reserve_depl;
    const double eff6 = rep.interaction.pol0_reserve_depl - rep.interaction.pol6_reserve_depl;
    const double eff8 = rep.interaction.pol0_reserve_depl - rep.interaction.pol8_reserve_depl;
    rep.interaction.substitution_index = eff8 - (eff2 + eff6);
    rep.interaction.non_additive_detected = std::abs(rep.interaction.substitution_index) > 1.0;

    for (const auto& h : rep.hypotheses) {
        if (h.primary.hampa_flag) rep.vacuous_flags.push_back(h.id + "_primary_hampa");
        if (h.secondary.hampa_flag) rep.vacuous_flags.push_back(h.id + "_secondary_hampa");
    }

    rep.max_conservation_residual = max_res;
    rep.constant_columns = const_cols;
    rep.all_metrics_finite = all_fin;
    rep.mean_observed_pairs = obs_sum / static_cast<double>(results.size());
    rep.mean_missing_pairs = miss_sum / static_cast<double>(results.size());
    rep.mean_self_pairs = self_sum / static_cast<double>(results.size());
    return rep;
}

} // namespace gye
