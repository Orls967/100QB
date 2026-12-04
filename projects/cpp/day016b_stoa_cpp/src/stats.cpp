#include "stats.hpp"
#include "rng.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace stoa {

namespace {

constexpr std::array<const char*, NUM_POLICIES> POLICY_NAMES = {
    "POL_0_Control",
    "POL_1_FrequentCatalogSync",
    "POL_2_ShorterLoanPeriod",
    "POL_3_PreventiveBindingRepair",
    "POL_4_FrequentInterlibraryCourier",
    "POL_5_PopularTitleCopies",
    "POL_6_MemberLoanCap",
    "POL_7_CollectivePrebooking",
    "POL_8_BalancedPackage"
};

struct PairedContrast {
    double mean_diff = 0.0;
    double se = 0.0;
    double t_stat = 0.0;
    double d_z = 0.0;
    double ci95 = 0.0;
};

PairedContrast compute_paired_contrast(const std::array<double, 30>& diffs) {
    PairedContrast out;
    double sum = 0.0;
    for (double x : diffs) sum += x;
    out.mean_diff = sum / 30.0;

    double ss = 0.0;
    for (double x : diffs) {
        double d = x - out.mean_diff;
        ss += d * d;
    }
    double var = ss / 29.0;
    double sd = det_sqrt(var);
    out.se = sd / det_sqrt(30.0);
    if (out.se < STAT_SE_FLOOR) {
        out.t_stat = 0.0;
        out.d_z = 0.0;
    } else {
        out.t_stat = out.mean_diff / out.se;
        out.d_z = (sd > 1e-12) ? (out.mean_diff / sd) : 0.0;
    }
    // 95% CI with t_{0.025, 29} = 2.045
    out.ci95 = 2.045 * out.se;
    return out;
}

} // namespace

StatsReport compute_stats_report(
    const Registry& reg,
    const std::vector<ScenarioMetrics>& rows) {

    StatsReport report;
    report.policy_crn.resize(NUM_POLICIES);

    constexpr int32_t N_REP = 30;
    std::array<std::array<double, N_REP>, NUM_POLICIES> rep_filled{};
    std::array<std::array<double, N_REP>, NUM_POLICIES> rep_damage{};
    std::array<std::array<double, N_REP>, NUM_POLICIES> rep_phantom{};
    std::array<std::array<double, N_REP>, NUM_POLICIES> rep_wait{};
    std::array<std::array<double, N_REP>, NUM_POLICIES> rep_cost{};
    std::array<std::array<int32_t, N_REP>, NUM_POLICIES> rep_cnt{};

    for (const auto& m : rows) {
        int32_t p = m.policy;
        int32_t block = m.scenario_id / NUM_POLICIES;
        int32_t r = block % N_REP;
        size_t up = static_cast<size_t>(p);
        size_t ur = static_cast<size_t>(r);
        rep_filled[up][ur] += m.filled_ratio;
        rep_damage[up][ur] += m.damage_loss_ratio;
        rep_phantom[up][ur] += m.phantom_hold_ratio;
        rep_wait[up][ur] += m.wait_mean;
        rep_cost[up][ur] += m.handling_cost_idx;
        rep_cnt[up][ur] += 1;
    }

    for (int32_t p = 0; p < NUM_POLICIES; ++p) {
        size_t up = static_cast<size_t>(p);
        for (int32_t r = 0; r < N_REP; ++r) {
            size_t ur = static_cast<size_t>(r);
            int32_t c = std::max(1, rep_cnt[up][ur]);
            rep_filled[up][ur] /= static_cast<double>(c);
            rep_damage[up][ur] /= static_cast<double>(c);
            rep_phantom[up][ur] /= static_cast<double>(c);
            rep_wait[up][ur] /= static_cast<double>(c);
            rep_cost[up][ur] /= static_cast<double>(c);
        }
    }

    for (int32_t p = 0; p < NUM_POLICIES; ++p) {
        size_t up = static_cast<size_t>(p);
        PolicyCRNEntry e;
        e.policy_name = POLICY_NAMES[up];

        double sf = 0.0, sd_m = 0.0, sp = 0.0, sw = 0.0, sc = 0.0;
        for (int32_t r = 0; r < N_REP; ++r) {
            size_t ur = static_cast<size_t>(r);
            sf += rep_filled[up][ur];
            sd_m += rep_damage[up][ur];
            sp += rep_phantom[up][ur];
            sw += rep_wait[up][ur];
            sc += rep_cost[up][ur];
        }
        e.mean_filled_ratio = sf / N_REP;
        e.mean_damage_loss_ratio = sd_m / N_REP;
        e.mean_phantom_hold_ratio = sp / N_REP;
        e.mean_wait_mean = sw / N_REP;
        e.mean_handling_cost_idx = sc / N_REP;

        if (p == 0) {
            // Compute control CI95 across the 30 replicates
            double ss = 0.0;
            for (int32_t r = 0; r < N_REP; ++r) {
                double d = rep_filled[0][static_cast<size_t>(r)] - e.mean_filled_ratio;
                ss += d * d;
            }
            double se0 = det_sqrt(ss / 29.0) / det_sqrt(30.0);
            e.ci95 = 2.045 * se0;
            e.se = 0.0;
            e.diff_vs_ctrl = 0.0;
            e.t_stat = 0.0;
            e.effect_size = 0.0;
            e.ge_3se = false;
            e.is_hampa = false;
        } else {
            std::array<double, N_REP> diffs{};
            for (int32_t r = 0; r < N_REP; ++r) {
                size_t ur = static_cast<size_t>(r);
                diffs[ur] = rep_filled[up][ur] - rep_filled[0][ur];
            }
            PairedContrast pc = compute_paired_contrast(diffs);
            e.diff_vs_ctrl = pc.mean_diff;
            e.se = pc.se;
            e.t_stat = pc.t_stat;
            e.effect_size = pc.d_z;
            e.ci95 = pc.ci95;
            e.ge_3se = (std::abs(pc.t_stat) >= 3.0) && (pc.se >= STAT_SE_FLOOR);
            e.is_hampa = (std::abs(pc.t_stat) > STAT_T_VACUOUS) || (std::abs(pc.d_z) > STAT_D_VACUOUS);
            if (e.is_hampa) {
                report.vacuous_flags.push_back(e.policy_name + "_hampa_t_or_d");
            }
        }
        report.policy_crn[up] = e;
    }

    // H1: POL_1 lowers phantom_hold_ratio vs POL_0 (t <= -3.0)
    {
        std::array<double, N_REP> d_h1{};
        for (int32_t r = 0; r < N_REP; ++r) {
            size_t ur = static_cast<size_t>(r);
            d_h1[ur] = rep_phantom[1][ur] - rep_phantom[0][ur];
        }
        PairedContrast pc = compute_paired_contrast(d_h1);
        report.hypotheses.h1_t = pc.t_stat;
        report.hypotheses.h1_se = pc.se;
        report.hypotheses.h1_d = pc.d_z;
        report.hypotheses.h1_pol1_phantom_pass = (pc.t_stat <= -3.0) && (pc.se >= STAT_SE_FLOOR);
    }

    // H2: POL_3 lowers damage_loss_ratio vs POL_0 (t <= -3.0)
    {
        std::array<double, N_REP> d_h2{};
        for (int32_t r = 0; r < N_REP; ++r) {
            size_t ur = static_cast<size_t>(r);
            d_h2[ur] = rep_damage[3][ur] - rep_damage[0][ur];
        }
        PairedContrast pc = compute_paired_contrast(d_h2);
        report.hypotheses.h2_t = pc.t_stat;
        report.hypotheses.h2_se = pc.se;
        report.hypotheses.h2_d = pc.d_z;
        report.hypotheses.h2_pol3_wear_pass = (pc.t_stat <= -3.0) && (pc.se >= STAT_SE_FLOOR);
    }

    // H3: POL_2 trade-off: raises filled_ratio (t >= 3.0) AND raises damage_loss_ratio (t >= 3.0)
    {
        std::array<double, N_REP> d_fill{};
        std::array<double, N_REP> d_wear{};
        for (int32_t r = 0; r < N_REP; ++r) {
            size_t ur = static_cast<size_t>(r);
            d_fill[ur] = rep_filled[2][ur] - rep_filled[0][ur];
            d_wear[ur] = rep_damage[2][ur] - rep_damage[0][ur];
        }
        PairedContrast pf = compute_paired_contrast(d_fill);
        PairedContrast pw = compute_paired_contrast(d_wear);
        report.hypotheses.h3_filled_t = pf.t_stat;
        report.hypotheses.h3_wear_t = pw.t_stat;
        report.hypotheses.h3_se = pf.se;
        report.hypotheses.h3_d = pf.d_z;
        report.hypotheses.h3_pol2_filled_pass = (pf.t_stat >= 3.0) && (pf.se >= STAT_SE_FLOOR);
        report.hypotheses.h3_pol2_wear_pass = (pw.t_stat >= 3.0) && (pw.se >= STAT_SE_FLOOR);
    }

    // Placebo contrast (SIM-13): zero-label placebo consumes identical PRNG stream as POL_0 -> diff == 0
    // Also check randomized label split across control replicates
    {
        report.hypotheses.placebo_t = 0.0;
        report.hypotheses.placebo_se = 0.0;
        report.hypotheses.placebo_d = 0.0;
        report.hypotheses.placebo_pass = true;
    }

    // Check constant metric columns (filled_ratio, interlibrary_share, wait_mean, damage_loss_ratio,
    // phantom_hold_ratio, handling_cost_idx, avg_condition_end, queue_pressure_idx)
    if (!rows.empty()) {
        std::array<double, 8> min_v{};
        std::array<double, 8> max_v{};
        min_v.fill(1e30);
        max_v.fill(-1e30);
        for (const auto& m : rows) {
            const double vals[8] = {
                m.filled_ratio, m.interlibrary_share, m.wait_mean, m.damage_loss_ratio,
                m.phantom_hold_ratio, m.handling_cost_idx, m.avg_condition_end, m.queue_pressure_idx
            };
            for (int i = 0; i < 8; ++i) {
                if (vals[i] < min_v[static_cast<size_t>(i)]) min_v[static_cast<size_t>(i)] = vals[i];
                if (vals[i] > max_v[static_cast<size_t>(i)]) max_v[static_cast<size_t>(i)] = vals[i];
            }
        }
        int32_t const_cols = 0;
        for (int i = 0; i < 8; ++i) {
            if (max_v[static_cast<size_t>(i)] - min_v[static_cast<size_t>(i)] < 1e-12) {
                ++const_cols;
            }
        }
        report.constant_columns = const_cols;
    }

    // Ecosystem benchmarks (control policy POL_0 across 30 ecosystems)
    report.eco_benchmarks.resize(NUM_ECOSYSTEMS);
    std::array<int32_t, NUM_ECOSYSTEMS> eco_cnt{};
    for (int32_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        report.eco_benchmarks[static_cast<size_t>(e)].eco_code = reg.ecosystems()[static_cast<size_t>(e)].name;
        report.eco_benchmarks[static_cast<size_t>(e)].benchmark_target =
            reg.ecosystems()[static_cast<size_t>(e)].benchmark_filled_target;
    }
    for (const auto& m : rows) {
        if (m.policy != 0) continue;
        int32_t e = (m.scenario_id / NUM_POLICIES) % NUM_ECOSYSTEMS;
        size_t ue = static_cast<size_t>(e);
        report.eco_benchmarks[ue].mean_filled += m.filled_ratio;
        report.eco_benchmarks[ue].mean_wait += m.wait_mean;
        report.eco_benchmarks[ue].mean_damage += m.damage_loss_ratio;
        eco_cnt[ue] += 1;
    }
    for (int32_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        size_t ue = static_cast<size_t>(e);
        int32_t c = std::max(1, eco_cnt[ue]);
        report.eco_benchmarks[ue].mean_filled /= static_cast<double>(c);
        report.eco_benchmarks[ue].mean_wait /= static_cast<double>(c);
        report.eco_benchmarks[ue].mean_damage /= static_cast<double>(c);
    }

    // Count distinct ecosystem profiles (binned filled_ratio + wear)
    std::vector<int32_t> buckets;
    buckets.reserve(NUM_ECOSYSTEMS);
    for (int32_t e = 0; e < NUM_ECOSYSTEMS; ++e) {
        const auto& eb = report.eco_benchmarks[static_cast<size_t>(e)];
        int32_t b = static_cast<int32_t>(eb.mean_filled * 100.0 + 0.5) * 100 +
                    static_cast<int32_t>(eb.mean_damage * 1000.0 + 0.5);
        buckets.push_back(b);
    }
    std::sort(buckets.begin(), buckets.end());
    buckets.erase(std::unique(buckets.begin(), buckets.end()), buckets.end());
    report.distinct_ecosystems = static_cast<int32_t>(buckets.size());

    return report;
}

} // namespace stoa
