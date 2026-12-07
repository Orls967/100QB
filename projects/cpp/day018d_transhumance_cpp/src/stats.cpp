#include "stats.hpp"

#include <algorithm>
#include <cmath>

namespace transhumance {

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
    if (ctrl.empty() || treat.empty()) {
        return mc;
    }

    double sum_c = 0.0;
    for (const auto* r : ctrl) {
        sum_c += extractor(*r);
    }
    double sum_t = 0.0;
    for (const auto* r : treat) {
        sum_t += extractor(*r);
    }
    mc.mean_ctrl = sum_c / static_cast<double>(ctrl.size());
    mc.mean_treat = sum_t / static_cast<double>(treat.size());
    mc.abs_diff = mc.mean_treat - mc.mean_ctrl;

    double var_c = 0.0;
    for (const auto* r : ctrl) {
        const double d = extractor(*r) - mc.mean_ctrl;
        var_c += d * d;
    }
    if (ctrl.size() > 1) {
        var_c /= static_cast<double>(ctrl.size() - 1);
    }

    double var_t = 0.0;
    for (const auto* r : treat) {
        const double d = extractor(*r) - mc.mean_treat;
        var_t += d * d;
    }
    if (treat.size() > 1) {
        var_t /= static_cast<double>(treat.size() - 1);
    }

    const double se_raw = std::sqrt(
        var_c / static_cast<double>(ctrl.size()) +
        var_t / static_cast<double>(treat.size()));
    const double se = std::max(se_raw, 1e-6);
    mc.se_diff = se;
    mc.welch_t = mc.abs_diff / se;
    const double pooled_sd = std::sqrt(0.5 * (var_c + var_t));
    mc.cohen_d = pooled_sd > 1e-12 ? mc.abs_diff / pooled_sd : 0.0;
    mc.vacuous = (std::abs(mc.welch_t) > 1000.0) || (std::abs(mc.cohen_d) > 50.0);

    if (std::abs(mc.mean_ctrl) > 1e-12) {
        mc.rel_pct = 100.0 * mc.abs_diff / mc.mean_ctrl;
        const double se_pct = 100.0 * se / std::abs(mc.mean_ctrl);
        mc.ci95_low_pct = mc.rel_pct - 1.96 * se_pct;
        mc.ci95_high_pct = mc.rel_pct + 1.96 * se_pct;
        if (expect_decrease) {
            mc.passed_threshold = (!mc.vacuous) && (mc.rel_pct <= -threshold_pct);
        } else {
            mc.passed_threshold = (!mc.vacuous) && (mc.rel_pct >= threshold_pct);
        }
    } else if (!expect_decrease && mc.mean_treat > 0.0) {
        mc.rel_pct = 100.0;
        mc.ci95_low_pct = 100.0;
        mc.ci95_high_pct = 100.0;
        mc.passed_threshold = !mc.vacuous;
    }
    return mc;
}

double group_mean(
    const std::vector<ScenarioResult>& results,
    int pol,
    double (*fn)(const ScenarioResult&)) {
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

double get_collision(const ScenarioResult& r) {
    return static_cast<double>(r.collision_death_unit);
}

double get_safe(const ScenarioResult& r) {
    return static_cast<double>(r.safe_crossing_unit);
}

} // namespace

AllStatsReport compute_stats_report(const std::vector<ScenarioResult>& results) {
    AllStatsReport rep;

    std::vector<const ScenarioResult*> d1_pol0, d1_pol2, d1_pol5;
    std::vector<const ScenarioResult*> all_pol0, all_pol3;

    double max_res = 0.0;
    double sum_obs = 0.0;
    double sum_miss = 0.0;
    double sum_self = 0.0;
    double sum_conn = 0.0;

    for (const auto& r : results) {
        if (r.disruption == 1) {
            if (r.pol == 0) d1_pol0.push_back(&r);
            if (r.pol == 2) d1_pol2.push_back(&r);
            if (r.pol == 5) d1_pol5.push_back(&r);
        }
        if (r.pol == 0) all_pol0.push_back(&r);
        if (r.pol == 3) all_pol3.push_back(&r);

        max_res = std::max(max_res, static_cast<double>(r.conservation_residual));
        sum_obs += static_cast<double>(r.observed_pairs);
        sum_miss += static_cast<double>(r.missing_pairs);
        sum_self += static_cast<double>(r.self_pairs);
        sum_conn += r.habitat_connectivity_ratio;
    }

    if (!results.empty()) {
        const double inv_n = 1.0 / static_cast<double>(results.size());
        rep.max_conservation_residual = max_res;
        rep.mean_observed_pairs = sum_obs * inv_n;
        rep.mean_missing_pairs = sum_miss * inv_n;
        rep.mean_self_pairs = sum_self * inv_n;
        rep.mean_habitat_connectivity = sum_conn * inv_n;
    }

    rep.h1.id = "H1_POL2_FenceBarrier";
    rep.h1.scope = "D1_SeasonalMigrationPulse: POL_2 vs POL_0";
    rep.h1.primary = compare_groups(
        "collision_death_unit", d1_pol0, d1_pol2,
        [](const ScenarioResult& r) { return static_cast<double>(r.collision_death_unit); },
        5.0, true);
    rep.h1.secondary = compare_groups(
        "turned_back_crossing_unit", d1_pol0, d1_pol2,
        [](const ScenarioResult& r) { return static_cast<double>(r.turned_back_crossing_unit); },
        3.0, false);
    rep.h1.vacuous = rep.h1.primary.vacuous || rep.h1.secondary.vacuous;
    rep.h1.corroborated =
        (!rep.h1.vacuous) && rep.h1.primary.passed_threshold && rep.h1.secondary.passed_threshold;
    if (rep.h1.primary.vacuous) rep.vacuous_flags.push_back(rep.h1.id + "_primary_hampa");
    if (rep.h1.secondary.vacuous) rep.vacuous_flags.push_back(rep.h1.id + "_secondary_hampa");

    rep.h2.id = "H2_POL3_SpeedDelay";
    rep.h2.scope = "All_Scenarios: POL_3 vs POL_0";
    rep.h2.primary = compare_groups(
        "collision_death_unit", all_pol0, all_pol3,
        [](const ScenarioResult& r) { return static_cast<double>(r.collision_death_unit); },
        5.0, true);
    rep.h2.secondary = compare_groups(
        "traffic_delay_tick_unit", all_pol0, all_pol3,
        [](const ScenarioResult& r) { return static_cast<double>(r.traffic_delay_tick_unit); },
        3.0, false);
    rep.h2.vacuous = rep.h2.primary.vacuous || rep.h2.secondary.vacuous;
    rep.h2.corroborated =
        (!rep.h2.vacuous) && rep.h2.primary.passed_threshold && rep.h2.secondary.passed_threshold;
    if (rep.h2.primary.vacuous) rep.vacuous_flags.push_back(rep.h2.id + "_primary_hampa");
    if (rep.h2.secondary.vacuous) rep.vacuous_flags.push_back(rep.h2.id + "_secondary_hampa");

    rep.h3.id = "H3_POL5_ClosureDiversion";
    rep.h3.scope = "D1_SeasonalMigrationPulse: POL_5 vs POL_0";
    rep.h3.primary = compare_groups(
        "safe_crossing_unit", d1_pol0, d1_pol5,
        [](const ScenarioResult& r) { return static_cast<double>(r.safe_crossing_unit); },
        5.0, false);
    rep.h3.secondary = compare_groups(
        "traffic_diversion_unit", d1_pol0, d1_pol5,
        [](const ScenarioResult& r) { return static_cast<double>(r.traffic_diversion_unit); },
        3.0, false);
    rep.h3.vacuous = rep.h3.primary.vacuous || rep.h3.secondary.vacuous;
    rep.h3.corroborated =
        (!rep.h3.vacuous) && rep.h3.primary.passed_threshold && rep.h3.secondary.passed_threshold;
    if (rep.h3.primary.vacuous) rep.vacuous_flags.push_back(rep.h3.id + "_primary_hampa");
    if (rep.h3.secondary.vacuous) rep.vacuous_flags.push_back(rep.h3.id + "_secondary_hampa");

    // Policy CRN summary across POL_0..POL_8
    for (int p = 0; p < 9; ++p) {
        auto& pc = rep.policy_crn[static_cast<std::size_t>(p)];
        pc.pol_id = p;
        pc.code = "POL_" + std::to_string(p);
        for (const auto& r : results) {
            if (r.pol == p) {
                ++pc.n;
                pc.mean_collision_death += static_cast<double>(r.collision_death_unit);
                pc.mean_safe_crossing += static_cast<double>(r.safe_crossing_unit);
                pc.mean_turned_back += static_cast<double>(r.turned_back_crossing_unit);
                pc.mean_traffic_delay += static_cast<double>(r.traffic_delay_tick_unit);
                pc.mean_traffic_diversion += static_cast<double>(r.traffic_diversion_unit);
                pc.mean_habitat_connectivity += r.habitat_connectivity_ratio;
            }
        }
        if (pc.n > 0) {
            const double inv = 1.0 / static_cast<double>(pc.n);
            pc.mean_collision_death *= inv;
            pc.mean_safe_crossing *= inv;
            pc.mean_turned_back *= inv;
            pc.mean_traffic_delay *= inv;
            pc.mean_traffic_diversion *= inv;
            pc.mean_habitat_connectivity *= inv;
        }
    }
    std::size_t active_levers = 0;
    const auto& p0 = rep.policy_crn[0];
    for (int p = 1; p < 9; ++p) {
        const auto& pc = rep.policy_crn[static_cast<std::size_t>(p)];
        const double delta =
            std::abs(pc.mean_collision_death - p0.mean_collision_death) +
            std::abs(pc.mean_safe_crossing - p0.mean_safe_crossing) +
            std::abs(pc.mean_turned_back - p0.mean_turned_back) +
            std::abs(pc.mean_traffic_delay - p0.mean_traffic_delay) +
            std::abs(pc.mean_traffic_diversion - p0.mean_traffic_diversion) +
            std::abs(pc.mean_habitat_connectivity - p0.mean_habitat_connectivity);
        if (delta > 1e-6) {
            ++active_levers;
        }
    }
    rep.active_policy_levers = active_levers;

    // Non-finite and constant metric column audit
    if (!results.empty()) {
        std::array<double, 10> mn{};
        std::array<double, 10> mx{};
        mn.fill(1e300);
        mx.fill(-1e300);
        for (const auto& r : results) {
            const std::array<double, 10> vals = {
                r.migr_drive_mean,
                static_cast<double>(r.safe_crossing_unit),
                static_cast<double>(r.failed_crossing_unit),
                static_cast<double>(r.turned_back_crossing_unit),
                static_cast<double>(r.collision_death_unit),
                static_cast<double>(r.traffic_delay_tick_unit),
                static_cast<double>(r.traffic_diversion_unit),
                r.structure_util_ratio,
                r.habitat_connectivity_ratio,
                r.fragmentation_index
            };
            for (std::size_t k = 0; k < vals.size(); ++k) {
                if (!std::isfinite(vals[k])) {
                    ++rep.non_finite_count;
                } else {
                    mn[k] = std::min(mn[k], vals[k]);
                    mx[k] = std::max(mx[k], vals[k]);
                }
            }
        }
        std::size_t const_cols = 0;
        for (std::size_t k = 0; k < mn.size(); ++k) {
            if (mx[k] - mn[k] <= 1e-12) {
                ++const_cols;
            }
        }
        rep.constant_metric_columns = const_cols;
    }

    rep.interaction.pol0_collision = group_mean(results, 0, get_collision);
    rep.interaction.pol1_collision = group_mean(results, 1, get_collision);
    rep.interaction.pol2_collision = group_mean(results, 2, get_collision);
    rep.interaction.pol8_collision = group_mean(results, 8, get_collision);
    rep.interaction.expected_additive_collision =
        rep.interaction.pol0_collision +
        (rep.interaction.pol1_collision - rep.interaction.pol0_collision) +
        (rep.interaction.pol2_collision - rep.interaction.pol0_collision);
    rep.interaction.interaction_delta_collision =
        rep.interaction.pol8_collision - rep.interaction.expected_additive_collision;

    rep.interaction.pol0_safe = group_mean(results, 0, get_safe);
    rep.interaction.pol1_safe = group_mean(results, 1, get_safe);
    rep.interaction.pol2_safe = group_mean(results, 2, get_safe);
    rep.interaction.pol8_safe = group_mean(results, 8, get_safe);
    rep.interaction.expected_additive_safe =
        rep.interaction.pol0_safe +
        (rep.interaction.pol1_safe - rep.interaction.pol0_safe) +
        (rep.interaction.pol2_safe - rep.interaction.pol0_safe);
    rep.interaction.interaction_delta_safe =
        rep.interaction.pol8_safe - rep.interaction.expected_additive_safe;

    return rep;
}

BenchSummary compute_bench_summary(const std::vector<double>& samples_ms) {
    BenchSummary bs;
    if (samples_ms.empty()) {
        return bs;
    }
    std::vector<double> sorted = samples_ms;
    std::sort(sorted.begin(), sorted.end());
    bs.min_ms = sorted.front();
    bs.max_ms = sorted.back();
    const std::size_t n = sorted.size();
    if (n % 2 == 1) {
        bs.median_ms = sorted[n / 2];
    } else {
        bs.median_ms = 0.5 * (sorted[n / 2 - 1] + sorted[n / 2]);
    }
    std::vector<double> devs(n);
    for (std::size_t i = 0; i < n; ++i) {
        devs[i] = std::abs(sorted[i] - bs.median_ms);
    }
    std::sort(devs.begin(), devs.end());
    if (n % 2 == 1) {
        bs.mad_ms = devs[n / 2];
    } else {
        bs.mad_ms = 0.5 * (devs[n / 2 - 1] + devs[n / 2]);
    }
    return bs;
}

} // namespace transhumance
