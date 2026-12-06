#include "stats.hpp"

#include <algorithm>
#include <cmath>
#include "ecosystems.hpp"

namespace zunft {

namespace {

template <typename Fn>
MetricContrast compare_groups(
    const std::string& metric_name,
    const std::vector<const ScenarioResult*>& ctrl,
    const std::vector<const ScenarioResult*>& treat,
    Fn extractor,
    double threshold_pct,
    bool expect_decrease) {
    MetricContrast mc;
    mc.metric_name = metric_name;
    mc.n_ctrl = ctrl.size();
    mc.n_treat = treat.size();
    if (ctrl.empty() || treat.empty()) return mc;

    double sum_c = 0.0;
    for (const auto* r : ctrl) sum_c += extractor(*r);
    double sum_t = 0.0;
    for (const auto* r : treat) sum_t += extractor(*r);
    mc.mean_ctrl = sum_c / static_cast<double>(ctrl.size());
    mc.mean_treat = sum_t / static_cast<double>(treat.size());
    mc.abs_diff = mc.mean_treat - mc.mean_ctrl;

    double var_c = 0.0;
    for (const auto* r : ctrl) {
        const double d = extractor(*r) - mc.mean_ctrl;
        var_c += d * d;
    }
    if (ctrl.size() > 1) var_c /= static_cast<double>(ctrl.size() - 1);

    double var_t = 0.0;
    for (const auto* r : treat) {
        const double d = extractor(*r) - mc.mean_treat;
        var_t += d * d;
    }
    if (treat.size() > 1) var_t /= static_cast<double>(treat.size() - 1);

    mc.se_diff = std::sqrt(
        var_c / static_cast<double>(ctrl.size()) +
        var_t / static_cast<double>(treat.size()));
    mc.welch_t = mc.se_diff > 1e-12 ? mc.abs_diff / mc.se_diff : 0.0;

    if (std::abs(mc.mean_ctrl) > 1e-12) {
        mc.rel_pct = 100.0 * mc.abs_diff / mc.mean_ctrl;
        const double se_pct = 100.0 * mc.se_diff / std::abs(mc.mean_ctrl);
        mc.ci95_low_pct = mc.rel_pct - 1.96 * se_pct;
        mc.ci95_high_pct = mc.rel_pct + 1.96 * se_pct;
        mc.passed_threshold = expect_decrease ? (mc.rel_pct <= -threshold_pct)
                                              : (mc.rel_pct >= threshold_pct);
    } else if (!expect_decrease && mc.mean_treat > 0.0) {
        mc.rel_pct = 100.0;
        mc.ci95_low_pct = 100.0;
        mc.ci95_high_pct = 100.0;
        mc.passed_threshold = true;
    }
    return mc;
}

double get_work(const ScenarioResult& r) { return static_cast<double>(r.completed_work_unit); }
double get_skill(const ScenarioResult& r) { return static_cast<double>(r.final_skill_hour_unit); }

double group_mean(const std::vector<ScenarioResult>& results, int pol, double (*fn)(const ScenarioResult&)) {
    double sum = 0.0;
    std::size_t cnt = 0;
    for (const auto& r : results) {
        if (r.pol == pol) {
            sum += fn(r);
            ++cnt;
        }
    }
    return cnt > 0 ? sum / static_cast<double>(cnt) : 0.0;
}

} // namespace

AllStatsReport compute_stats_report(const std::vector<ScenarioResult>& results) {
    AllStatsReport rep;
    std::vector<const ScenarioResult*> d1_pol0, d1_pol1, d1_pol3;
    std::vector<const ScenarioResult*> all_pol0, all_pol2;

    double max_res = 0.0;
    double sum_obs = 0.0, sum_miss = 0.0, sum_self = 0.0;
    double min_work = 1e18, max_work = -1e18;
    double min_waste = 1e18, max_waste = -1e18;
    double min_skill = 1e18, max_skill = -1e18;

    const auto& pol_cat = policy_catalog();
    for (int p = 0; p < 9; ++p) {
        rep.policy_crn[static_cast<std::size_t>(p)].pol_id = p;
        rep.policy_crn[static_cast<std::size_t>(p)].code = pol_cat[static_cast<std::size_t>(p)].code;
    }

    for (const auto& r : results) {
        if (r.disruption == 1) {
            if (r.pol == 0) d1_pol0.push_back(&r);
            if (r.pol == 1) d1_pol1.push_back(&r);
            if (r.pol == 3) d1_pol3.push_back(&r);
        }
        if (r.pol == 0) all_pol0.push_back(&r);
        if (r.pol == 2) all_pol2.push_back(&r);

        auto& pc = rep.policy_crn[static_cast<std::size_t>(r.pol)];
        pc.n += 1;
        pc.mean_completed_work += static_cast<double>(r.completed_work_unit);
        pc.mean_wasted_material += static_cast<double>(r.wasted_material_unit);
        pc.mean_final_skill += static_cast<double>(r.final_skill_hour_unit);
        pc.mean_applied_skill += static_cast<double>(r.applied_skill_hour_unit);
        pc.mean_procured_material += static_cast<double>(r.procured_material_unit);
        pc.mean_authenticity_loss += static_cast<double>(r.authenticity_loss_unit);

        max_res = std::max(max_res, static_cast<double>(r.conservation_residual));
        sum_obs += static_cast<double>(r.observed_pairs);
        sum_miss += static_cast<double>(r.missing_pairs);
        sum_self += static_cast<double>(r.self_pairs);

        min_work = std::min(min_work, static_cast<double>(r.completed_work_unit));
        max_work = std::max(max_work, static_cast<double>(r.completed_work_unit));
        min_waste = std::min(min_waste, static_cast<double>(r.wasted_material_unit));
        max_waste = std::max(max_waste, static_cast<double>(r.wasted_material_unit));
        min_skill = std::min(min_skill, static_cast<double>(r.final_skill_hour_unit));
        max_skill = std::max(max_skill, static_cast<double>(r.final_skill_hour_unit));
    }

    for (auto& pc : rep.policy_crn) {
        if (pc.n > 0) {
            const double inv = 1.0 / static_cast<double>(pc.n);
            pc.mean_completed_work *= inv;
            pc.mean_wasted_material *= inv;
            pc.mean_final_skill *= inv;
            pc.mean_applied_skill *= inv;
            pc.mean_procured_material *= inv;
            pc.mean_authenticity_loss *= inv;
        }
    }

    if (!results.empty()) {
        const double inv = 1.0 / static_cast<double>(results.size());
        rep.max_conservation_residual = max_res;
        rep.mean_observed_pairs = sum_obs * inv;
        rep.mean_missing_pairs = sum_miss * inv;
        rep.mean_self_pairs = sum_self * inv;
        if (max_work <= min_work) rep.constant_metric_columns += 1;
        if (max_waste <= min_waste) rep.constant_metric_columns += 1;
        if (max_skill <= min_skill) rep.constant_metric_columns += 1;
    }

    rep.h1.id = "H1_POL1_ReserveWaste";
    rep.h1.scope = "D1_MaterialShortage: POL_1 vs POL_0";
    rep.h1.primary = compare_groups(
        "completed_work_unit", d1_pol0, d1_pol1,
        [](const ScenarioResult& r) { return static_cast<double>(r.completed_work_unit); },
        5.0, false);
    rep.h1.secondary = compare_groups(
        "wasted_material_unit", d1_pol0, d1_pol1,
        [](const ScenarioResult& r) { return static_cast<double>(r.wasted_material_unit); },
        3.0, false);
    rep.h1.corroborated = rep.h1.primary.passed_threshold && rep.h1.secondary.passed_threshold;

    rep.h2.id = "H2_POL2_ApprenticeLag";
    rep.h2.scope = "All_Scenarios: POL_2 vs POL_0";
    rep.h2.primary = compare_groups(
        "final_skill_hour_unit", all_pol0, all_pol2,
        [](const ScenarioResult& r) { return static_cast<double>(r.final_skill_hour_unit); },
        5.0, false);
    rep.h2.secondary = compare_groups(
        "applied_skill_hour_unit", all_pol0, all_pol2,
        [](const ScenarioResult& r) { return static_cast<double>(r.applied_skill_hour_unit); },
        3.0, true);
    rep.h2.corroborated = rep.h2.primary.passed_threshold && rep.h2.secondary.passed_threshold;

    rep.h3.id = "H3_POL3_SalvageAuthenticity";
    rep.h3.scope = "D1_MaterialShortage: POL_3 vs POL_0";
    rep.h3.primary = compare_groups(
        "procured_material_unit", d1_pol0, d1_pol3,
        [](const ScenarioResult& r) { return static_cast<double>(r.procured_material_unit); },
        5.0, true);
    rep.h3.secondary = compare_groups(
        "authenticity_loss_unit", d1_pol0, d1_pol3,
        [](const ScenarioResult& r) { return static_cast<double>(r.authenticity_loss_unit); },
        3.0, false);
    rep.h3.corroborated = rep.h3.primary.passed_threshold && rep.h3.secondary.passed_threshold;

    rep.interaction.pol0_work = group_mean(results, 0, get_work);
    rep.interaction.pol1_work = group_mean(results, 1, get_work);
    rep.interaction.pol2_work = group_mean(results, 2, get_work);
    rep.interaction.pol8_work = group_mean(results, 8, get_work);
    rep.interaction.expected_additive_work =
        rep.interaction.pol0_work +
        (rep.interaction.pol1_work - rep.interaction.pol0_work) +
        (rep.interaction.pol2_work - rep.interaction.pol0_work);
    rep.interaction.interaction_delta_work =
        rep.interaction.pol8_work - rep.interaction.expected_additive_work;

    rep.interaction.pol0_skill = group_mean(results, 0, get_skill);
    rep.interaction.pol1_skill = group_mean(results, 1, get_skill);
    rep.interaction.pol2_skill = group_mean(results, 2, get_skill);
    rep.interaction.pol8_skill = group_mean(results, 8, get_skill);
    rep.interaction.expected_additive_skill =
        rep.interaction.pol0_skill +
        (rep.interaction.pol1_skill - rep.interaction.pol0_skill) +
        (rep.interaction.pol2_skill - rep.interaction.pol0_skill);
    rep.interaction.interaction_delta_skill =
        rep.interaction.pol8_skill - rep.interaction.expected_additive_skill;

    return rep;
}

} // namespace zunft
