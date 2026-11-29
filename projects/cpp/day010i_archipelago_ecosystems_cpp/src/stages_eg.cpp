#include "stages.hpp"
#include "config.hpp"
#include "model.hpp"
#include "rng.hpp"
#include "scenario.hpp"
#include "stats.hpp"
#include "svg.hpp"
#include <chrono>
#include <cstdio>

namespace nawasagara {

namespace {
double secs_since(std::chrono::steady_clock::time_point t0) {
    return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
}
std::string bstr(bool v) { return v ? "true" : "false"; }
struct SvgSpec {
    std::string fam;
    std::string file;
    std::string title;
    std::string body;
};
} // namespace

void run_groups_eg(RunContext& ctx, SharedMetrics10i& m, const std::array<uint64_t, 3>& worker_hashes, bool repeat_identical) {
    const auto& ecos = ecosystems();
    const auto& dists = disturbances();
    const auto& envs = env_regimes();
    const auto& strats = strategies();
    const auto& conns = connectivities();
    const auto& harvs = harvests();
    const auto& inits = init_regimes();
    const auto& sents = sentinels_10i();

    // S39: Five strategies
    auto t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s39_rows;
    for (const auto& st : strats) {
        s39_rows.push_back({st.code, st.name, fmt_fp4(st.cost_units_fp), fmt_fp4(st.habitat_boost_fp), fmt_fp4(st.keystone_prot_fp), fmt_fp4(st.corridor_boost_fp)});
    }
    ctx.write_csv("S39", "s39_strategies.csv", {"strat_id", "name", "cost", "hab_boost", "keystone_prot", "corridor_boost"}, s39_rows, "stage_csv");
    ctx.record_stage("S39", "strategies_5", secs_since(t0), 1);

    // S40: Budget audit
    t0 = std::chrono::steady_clock::now();
    bool budget_eq = true;
    std::vector<std::vector<std::string>> s40_rows;
    for (int mi = 1; mi <= 4; ++mi) {
        const auto& s = strats[static_cast<size_t>(mi)];
        int64_t sum = s.habitat_cost_fp + s.keystone_cost_fp + s.corridor_cost_fp;
        if (sum != 1200000 || sum != s.cost_units_fp) budget_eq = false;
        s40_rows.push_back({s.code, fmt_fp4(s.habitat_cost_fp), fmt_fp4(s.keystone_cost_fp), fmt_fp4(s.corridor_cost_fp), fmt_fp4(sum), bstr(sum == 1200000)});
    }
    m.budget_eq = budget_eq;
    ctx.write_csv("S40", "s40_budget_audit.csv", {"strat_id", "hab_cost", "key_cost", "corr_cost", "total_cost", "eq_120"}, s40_rows, "stage_csv");
    ctx.record_stage("S40", "budget_audit", secs_since(t0), 1);

    // S41: Job generator
    t0 = std::chrono::steady_clock::now();
    auto jobs = build_factorial_jobs(ctx.small);
    ctx.write_csv("S41", "s41_job_generator.csv", {"scale", "total_jobs"}, {{ctx.small ? "small" : "full", std::to_string(jobs.size())}}, "stage_csv");
    ctx.record_stage("S41", "job_generator", secs_since(t0), 1);

    // S42: Job count check
    t0 = std::chrono::steady_clock::now();
    size_t expected = ctx.small ? (4 * 2 * 5 * 2 * 2 * 2) : 15360;
    ctx.write_csv("S42", "s42_job_count_check.csv", {"expected", "actual", "match"}, {{std::to_string(expected), std::to_string(jobs.size()), bstr(jobs.size() == expected)}}, "stage_csv");
    ctx.record_stage("S42", "job_count_check", secs_since(t0), 1);

    // S43: Parallel deterministic execution
    t0 = std::chrono::steady_clock::now();
    auto recs = run_factorial(jobs, ctx.workers);
    m.total_scenarios = static_cast<int>(recs.size());
    int64_t sum_bio = 0, sum_jain = 0, sum_recov = 0, max_err = 0;
    for (const auto& r : recs) {
        sum_bio += r.total_bio_fp;
        sum_jain += r.jain_fp;
        sum_recov += r.mean_recov_fp;
        if (r.mass_bal_err_fp > max_err) max_err = r.mass_bal_err_fp;
    }
    if (max_err > m.max_mass_bal_err_fp) m.max_mass_bal_err_fp = max_err;
    int64_t n_recs = max64(1, static_cast<int64_t>(recs.size()));
    m.mean_total_bio_fp = sum_bio / n_recs;
    m.mean_jain_fp = sum_jain / n_recs;
    m.mean_recov_fp = sum_recov / n_recs;
    ctx.write_csv("S43", "s43_parallel_exec.csv", {"scenarios", "mean_total_bio", "mean_jain", "mean_recov", "max_mass_err"}, {{
        std::to_string(recs.size()), fmt_fp4(m.mean_total_bio_fp), fmt_fp4(m.mean_jain_fp), fmt_fp4(m.mean_recov_fp), fmt_fp4(max_err),
    }}, "stage_csv");
    ctx.record_stage("S43", "parallel_exec", secs_since(t0), 1);

    // S44: Write 15,360 scenario CSVs
    t0 = std::chrono::steady_clock::now();
    write_scenario_batch(ctx, recs);
    ctx.record_stage("S44", "write_scenario_csvs", secs_since(t0), static_cast<int>(recs.size()));

    // S45: Regime aggregates
    t0 = std::chrono::steady_clock::now();
    int64_t dist_sum[8]{}, dist_cnt[8]{};
    for (const auto& r : recs) {
        dist_sum[r.di] += r.total_bio_fp;
        dist_cnt[r.di]++;
    }
    std::vector<std::vector<std::string>> s45_rows;
    for (int di = 0; di < 8; ++di) {
        int64_t mean_b = dist_sum[di] / max64(1, dist_cnt[di]);
        s45_rows.push_back({dists[static_cast<size_t>(di)].code, std::to_string(dist_cnt[di]), fmt_fp4(mean_b)});
    }
    ctx.write_csv("S45", "s45_regime_aggregates.csv", {"dist_id", "count", "mean_total_bio"}, s45_rows, "stage_csv");
    ctx.record_stage("S45", "regime_aggregates", secs_since(t0), 1);

    // S46: Strategy comparison
    t0 = std::chrono::steady_clock::now();
    int64_t strat_bio[5]{}, strat_jain[5]{}, strat_recov[5]{}, strat_cnt[5]{};
    for (const auto& r : recs) {
        strat_bio[r.mi] += r.total_bio_fp;
        strat_jain[r.mi] += r.jain_fp;
        strat_recov[r.mi] += r.mean_recov_fp;
        strat_cnt[r.mi]++;
    }
    std::vector<std::vector<std::string>> s46_rows;
    for (int mi = 0; mi < 5; ++mi) {
        int64_t c = max64(1, strat_cnt[mi]);
        s46_rows.push_back({strats[static_cast<size_t>(mi)].code, fmt_fp4(strat_bio[mi] / c), fmt_fp4(strat_jain[mi] / c), fmt_fp4(strat_recov[mi] / c)});
    }
    ctx.write_csv("S46", "s46_strategy_comparison.csv", {"strat_id", "mean_total_bio", "mean_jain", "mean_recov"}, s46_rows, "stage_csv");
    ctx.record_stage("S46", "strategy_comparison", secs_since(t0), 1);

    // S47: Ecosystem comparison + per-ecosystem summaries
    t0 = std::chrono::steady_clock::now();
    int64_t eco_sum[N_ECOS]{};
    for (const auto& r : recs) {
        for (int e = 0; e < N_ECOS; ++e) eco_sum[e] += r.eco_final_bio_fp[static_cast<size_t>(e)];
    }
    std::vector<std::vector<std::string>> s47_rows;
    for (int e = 0; e < N_ECOS; ++e) {
        size_t ue = static_cast<size_t>(e);
        int64_t mean_eb = eco_sum[e] / n_recs;
        s47_rows.push_back({ecos[ue].code, ecos[ue].target_name, fmt_fp4(mean_eb)});
        std::string eco_rel = "ecosystems/" + ecos[ue].slug + "/summary_" + ecos[ue].slug + ".csv";
        ctx.write_csv("S47", eco_rel, {"eco", "scenarios", "mean_final_bio", "target_metric"}, {{
            ecos[ue].code, std::to_string(recs.size()), fmt_fp4(mean_eb), ecos[ue].target_name,
        }}, "eco_csv");
    }
    ctx.write_csv("S47", "s47_ecosystem_comparison.csv", {"eco", "target_metric", "mean_final_bio"}, s47_rows, "stage_csv");
    ctx.record_stage("S47", "ecosystem_comparison", secs_since(t0), 1 + N_ECOS);

    // S48: Factorial manifest
    t0 = std::chrono::steady_clock::now();
    ctx.write_csv("S48", "s48_factorial_manifest.csv", {"total_scenarios", "master_csv", "mean_total_bio"}, {{
        std::to_string(recs.size()), "large_s48_all_15360.csv", fmt_fp4(m.mean_total_bio_fp),
    }}, "stage_csv");
    ctx.record_stage("S48", "factorial_manifest", secs_since(t0), 1);

    // S49: 32 sentinels x 2 traces
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> trace_rows;
    for (size_t sid = 0; sid < sents.size(); ++sid) {
        const auto& tup = sents[sid];
        for (int mi : {0, 4}) {
            SimParams p = default_sim_params(tup[0], tup[1], mi, tup[3], tup[4], tup[5]);
            p.record_trace = true;
            SimResult r = run_ecosystem_sim(p);
            std::vector<std::vector<std::string>> t_rows;
            t_rows.reserve(N_STEPS);
            for (int step = 0; step < N_STEPS; ++step) {
                size_t us = static_cast<size_t>(step);
                t_rows.push_back({
                    std::to_string(step), fmt_fp4(r.trace->total_bio_fp[us]),
                    fmt_fp4(r.trace->eco_biomass_fp[0][us]), fmt_fp4(r.trace->eco_biomass_fp[1][us]),
                    fmt_fp4(r.trace->eco_biomass_fp[2][us]), fmt_fp4(r.trace->eco_biomass_fp[3][us]),
                });
            }
            char rel_buf[96], sn_buf[16];
            std::snprintf(sn_buf, sizeof(sn_buf), "SN%02zu", sid + 1);
            std::snprintf(rel_buf, sizeof(rel_buf), "traces/tr_sn%02zu_%s.csv", sid + 1, strats[static_cast<size_t>(mi)].code.c_str());
            ctx.write_csv("S49", rel_buf, {"step", "total_bio", "mangrove_bio", "seagrass_bio", "coral_bio", "forest_bio"}, t_rows, "trace_csv");
            if (mi == 0) trace_rows.push_back({sn_buf, dists[static_cast<size_t>(tup[0])].code, fmt_fp4(r.total_biomass_fp)});
        }
    }
    ctx.write_csv("S49", "s49_sentinels_overview.csv", {"sentinel", "dist_id", "m0_total_bio"}, trace_rows, "stage_csv");
    ctx.record_stage("S49", "sentinels_and_traces", secs_since(t0), 65);

    // S50: Temporal trace summary
    t0 = std::chrono::steady_clock::now();
    ctx.write_csv("S50", "s50_temporal_summary.csv", {"sentinels", "steps_per_trace", "traces_written"}, {{"32", std::to_string(N_STEPS), "64"}}, "stage_csv");
    ctx.record_stage("S50", "temporal_summary", secs_since(t0), 1);

    // S51: CRN Ensemble
    t0 = std::chrono::steady_clock::now();
    int n_reps = ctx.small ? 32 : 128;
    m.crn_reps = n_reps;
    struct CrnTask { int sid; int rep; };
    struct CrnOut {
        int sid = 0;
        int rep = 0;
        int64_t bio[5]{};
        int64_t recov[5]{};
        int64_t eco_bio[5][N_ECOS]{};
    };
    std::vector<CrnTask> crn_tasks;
    crn_tasks.reserve(sents.size() * static_cast<size_t>(n_reps));
    for (int sid = 0; sid < static_cast<int>(sents.size()); ++sid) {
        for (int rep = 0; rep < n_reps; ++rep) crn_tasks.push_back({sid, rep});
    }
    auto crn_outs = parallel_map(crn_tasks, ctx.workers, [&](const CrnTask& t) {
        const auto& tup = sents[static_cast<size_t>(t.sid)];
        CRNShock sh = sample_crn_shock(t.sid, t.rep);
        CrnOut out;
        out.sid = t.sid;
        out.rep = t.rep;
        for (int mi = 0; mi < 5; ++mi) {
            SimParams p = default_sim_params(tup[0], tup[1], mi, tup[3], tup[4], tup[5]);
            p.dist_mult_fp = sh.dist_mult_fp;
            p.env_shift_fp = sh.env_shift_fp;
            p.inflow_mult_fp = sh.inflow_mult_fp;
            SimResult r = run_ecosystem_sim(p);
            out.bio[mi] = r.total_biomass_fp;
            out.recov[mi] = r.mean_recovery_step;
            for (int e = 0; e < N_ECOS; ++e) out.eco_bio[mi][e] = r.eco[static_cast<size_t>(e)].final_biomass_fp;
        }
        return out;
    });
    ctx.write_csv("S51", "s51_crn_ensemble.csv", {"sentinels", "strategies", "reps", "total_evals"}, {{
        std::to_string(sents.size()), "5", std::to_string(n_reps), std::to_string(crn_outs.size() * 5),
    }}, "stage_csv");
    ctx.record_stage("S51", "crn_ensemble", secs_since(t0), 1);

    // S52: CRN CI95
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::vector<int64_t>>> grid_bio(sents.size(), std::vector<std::vector<int64_t>>(5, std::vector<int64_t>(static_cast<size_t>(n_reps))));
    std::vector<std::vector<std::vector<std::vector<int64_t>>>> grid_eco(sents.size(), std::vector<std::vector<std::vector<int64_t>>>(5, std::vector<std::vector<int64_t>>(N_ECOS, std::vector<int64_t>(static_cast<size_t>(n_reps)))));
    for (const auto& o : crn_outs) {
        for (int mi = 0; mi < 5; ++mi) {
            grid_bio[static_cast<size_t>(o.sid)][static_cast<size_t>(mi)][static_cast<size_t>(o.rep)] = o.bio[mi];
            for (int e = 0; e < N_ECOS; ++e) grid_eco[static_cast<size_t>(o.sid)][static_cast<size_t>(mi)][static_cast<size_t>(e)][static_cast<size_t>(o.rep)] = o.eco_bio[mi][e];
        }
    }
    std::vector<std::vector<std::string>> s52_rows;
    for (size_t sid = 0; sid < sents.size(); ++sid) {
        char sn[16];
        std::snprintf(sn, sizeof(sn), "SN%02zu", sid + 1);
        for (int mi = 0; mi < 5; ++mi) {
            int64_t mu = 0, lo = 0, hi = 0;
            ci95_fp(grid_bio[sid][static_cast<size_t>(mi)], mu, lo, hi);
            s52_rows.push_back({sn, strats[static_cast<size_t>(mi)].code, fmt_fp4(mu), fmt_fp4(lo), fmt_fp4(hi)});
        }
    }
    ctx.write_csv("S52", "s52_crn_ci95.csv", {"sentinel", "strat_id", "mean_bio", "ci95_lo", "ci95_hi"}, s52_rows, "stage_csv");
    ctx.record_stage("S52", "crn_ci95", secs_since(t0), 1);

    // S53: CRN Paired Contrasts
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s53_rows;
    int64_t sum_diff = 0;
    for (size_t sid = 0; sid < sents.size(); ++sid) {
        char sn[16];
        std::snprintf(sn, sizeof(sn), "SN%02zu", sid + 1);
        for (int mi = 1; mi <= 4; ++mi) {
            std::vector<int64_t> diffs(static_cast<size_t>(n_reps));
            for (int rep = 0; rep < n_reps; ++rep) {
                diffs[static_cast<size_t>(rep)] = grid_bio[sid][static_cast<size_t>(mi)][static_cast<size_t>(rep)] - grid_bio[sid][0][static_cast<size_t>(rep)];
            }
            int64_t mu = 0, lo = 0, hi = 0;
            ci95_fp(diffs, mu, lo, hi);
            if (mi == 4) sum_diff += mu;
            s53_rows.push_back({sn, strats[static_cast<size_t>(mi)].code, fmt_fp4(mu), fmt_fp4(lo), fmt_fp4(hi)});
        }
    }
    m.crn_paired_diff_fp = sum_diff / static_cast<int64_t>(sents.size());
    ctx.write_csv("S53", "s53_crn_paired_contrasts.csv", {"sentinel", "strat_vs_m0", "mean_diff", "ci95_lo", "ci95_hi"}, s53_rows, "stage_csv");
    ctx.record_stage("S53", "crn_paired_contrasts", secs_since(t0), 1);

    // S54: Disturbance sensitivity
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s54_rows;
    for (int di = 0; di < 8; ++di) {
        SimResult r0 = run_ecosystem_sim(default_sim_params(di, 1, 0, 2, 1, 0));
        SimResult r4 = run_ecosystem_sim(default_sim_params(di, 1, 4, 2, 1, 0));
        s54_rows.push_back({dists[static_cast<size_t>(di)].code, fmt_fp4(r0.total_biomass_fp), fmt_fp4(r4.total_biomass_fp), fmt_fp4(r4.total_biomass_fp - r0.total_biomass_fp)});
    }
    ctx.write_csv("S54", "s54_disturbance_sens.csv", {"dist_id", "m0_bio", "m4_bio", "m4_gain"}, s54_rows, "stage_csv");
    ctx.record_stage("S54", "disturbance_sens", secs_since(t0), 1);

    // S55: Entity count sensitivity
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s55_rows;
    for (int e = 0; e < N_ECOS; ++e) {
        s55_rows.push_back({ecos[static_cast<size_t>(e)].code, "32", fmt_fp4(ecos[static_cast<size_t>(e)].base_cap_fp)});
    }
    ctx.write_csv("S55", "s55_entity_count_sens.csv", {"eco", "entities_per_eco", "base_cap"}, s55_rows, "stage_csv");
    ctx.record_stage("S55", "entity_count_sens", secs_since(t0), 1);

    // S56: Convergence
    t0 = std::chrono::steady_clock::now();
    std::vector<std::vector<std::string>> s56_rows;
    for (int n_sub : {16, 32, 64, 128}) {
        int ns = n_sub > n_reps ? n_reps : n_sub;
        std::vector<int64_t> sub(grid_bio[7][4].begin(), grid_bio[7][4].begin() + ns);
        int64_t mu = 0, lo = 0, hi = 0;
        ci95_fp(sub, mu, lo, hi);
        s56_rows.push_back({std::to_string(ns), fmt_fp4(hi - lo)});
    }
    ctx.write_csv("S56", "s56_convergence.csv", {"n_reps", "ci95_width"}, s56_rows, "stage_csv");
    ctx.record_stage("S56", "convergence", secs_since(t0), 1);

    // S57: E1 + E2 SVGs (80)
    t0 = std::chrono::steady_clock::now();
    struct E12Task { bool is_e1; int ei, vi, ci; };
    std::vector<E12Task> e12_tasks;
    for (int ei = 0; ei < N_ECOS; ++ei) {
        for (int vi = 0; vi < 4; ++vi) {
            e12_tasks.push_back({true, ei, vi, 0});
            for (int ci = 0; ci < 4; ++ci) e12_tasks.push_back({false, ei, vi, ci});
        }
    }
    auto e12_svgs = parallel_map(e12_tasks, ctx.workers, [&](const E12Task& t) -> SvgSpec {
        if (t.is_e1) {
            std::vector<int64_t> vals(5);
            for (int mi = 0; mi < 5; ++mi) vals[static_cast<size_t>(mi)] = run_ecosystem_sim(default_sim_params(t.ei + 2, t.vi, mi, 2, 1, 0)).eco[static_cast<size_t>(t.ei)].final_biomass_fp;
            std::string title = "E1 " + ecos[static_cast<size_t>(t.ei)].code + " " + envs[static_cast<size_t>(t.vi)].code;
            std::string file = "day010i_E1_eco_" + ecos[static_cast<size_t>(t.ei)].code + "_" + envs[static_cast<size_t>(t.vi)].code + ".svg";
            return {"E1", file, title, render_bar_svg(title, "Final biomass by strategy M0..M4", {"M0", "M1", "M2", "M3", "M4"}, vals, "fp")};
        }
        SimResult r = run_ecosystem_sim(default_sim_params(t.ei + 2, t.vi, 4, t.ci, 1, 0));
        std::vector<int64_t> vals{r.role_contrib_fp[ROLE_PRODUCER], r.role_contrib_fp[ROLE_PREY], r.role_contrib_fp[ROLE_PREDATOR], r.role_contrib_fp[ROLE_DECOMPOSER]};
        std::string title = "E2 Roles " + ecos[static_cast<size_t>(t.ei)].code + " " + envs[static_cast<size_t>(t.vi)].code + " " + conns[static_cast<size_t>(t.ci)].code;
        std::string file = "day010i_E2_role_" + ecos[static_cast<size_t>(t.ei)].code + "_" + envs[static_cast<size_t>(t.vi)].code + "_" + conns[static_cast<size_t>(t.ci)].code + ".svg";
        return {"E2", file, title, render_bar_svg(title, "Role flux (PROD/PREY/PRED/DEC)", {"PROD", "PREY", "PRED", "DEC"}, vals, "flux")};
    });
    for (const auto& s : e12_svgs) ctx.write_svg(s.fam, s.file, s.title, s.body);
    ctx.record_stage("S57", "svg_eco_and_roles", secs_since(t0), static_cast<int>(e12_svgs.size()));

    // S58: E3 SVGs (96)
    t0 = std::chrono::steady_clock::now();
    struct E3Task { int di, vi, hi; };
    std::vector<E3Task> e3_tasks;
    for (int di = 0; di < 8; ++di)
        for (int vi = 0; vi < 4; ++vi)
            for (int hi = 0; hi < 3; ++hi) e3_tasks.push_back({di, vi, hi});
    auto e3_svgs = parallel_map(e3_tasks, ctx.workers, [&](const E3Task& t) -> SvgSpec {
        SimResult r = run_ecosystem_sim(default_sim_params(t.di, t.vi, 4, 2, t.hi, 0));
        std::vector<int64_t> vals{r.eco[0].final_biomass_fp, r.eco[1].final_biomass_fp, r.eco[2].final_biomass_fp, r.eco[3].final_biomass_fp};
        std::string title = "E3 Flow " + dists[static_cast<size_t>(t.di)].code + " " + envs[static_cast<size_t>(t.vi)].code + " " + harvs[static_cast<size_t>(t.hi)].code;
        std::string file = "day010i_E3_flow_" + dists[static_cast<size_t>(t.di)].code + "_" + envs[static_cast<size_t>(t.vi)].code + "_" + harvs[static_cast<size_t>(t.hi)].code + ".svg";
        return {"E3", file, title, render_bar_svg(title, "Ecosystem final biomass", {"MANG", "SEAG", "CORAL", "FOR"}, vals, "fp")};
    });
    for (const auto& s : e3_svgs) ctx.write_svg(s.fam, s.file, s.title, s.body);
    ctx.record_stage("S58", "svg_trophic_flows", secs_since(t0), static_cast<int>(e3_svgs.size()));

    // S59: E4 (160) + E5 (192) = 352 SVGs
    t0 = std::chrono::steady_clock::now();
    struct E4Task { int ei, di, mi; };
    std::vector<E4Task> e4_tasks;
    for (int ei = 0; ei < N_ECOS; ++ei)
        for (int di = 0; di < 8; ++di)
            for (int mi = 0; mi < 5; ++mi) e4_tasks.push_back({ei, di, mi});
    auto e4_svgs = parallel_map(e4_tasks, ctx.workers, [&](const E4Task& t) -> SvgSpec {
        SimParams p = default_sim_params(t.di, 1, t.mi, 2, 1, 0);
        p.record_trace = true;
        SimResult r = run_ecosystem_sim(p);
        std::string title = "E4 " + ecos[static_cast<size_t>(t.ei)].code + " " + dists[static_cast<size_t>(t.di)].code + " " + strats[static_cast<size_t>(t.mi)].code;
        std::string file = "day010i_E4_tr_" + ecos[static_cast<size_t>(t.ei)].code + "_" + dists[static_cast<size_t>(t.di)].code + "_" + strats[static_cast<size_t>(t.mi)].code + ".svg";
        return {"E4", file, title, render_series_svg(title, "120-step biomass trajectory", {r.trace->eco_biomass_fp[static_cast<size_t>(t.ei)]}, {ecos[static_cast<size_t>(t.ei)].code})};
    });
    for (const auto& s : e4_svgs) ctx.write_svg(s.fam, s.file, s.title, s.body);
    auto e5_svgs = parallel_map(e3_tasks, ctx.workers, [&](const E3Task& t) -> std::array<SvgSpec, 2> {
        std::vector<int64_t> vals_b(5), vals_j(5);
        for (int mi = 0; mi < 5; ++mi) {
            SimResult r = run_ecosystem_sim(default_sim_params(t.di, t.vi, mi, 2, t.hi, 0));
            vals_b[static_cast<size_t>(mi)] = r.total_biomass_fp;
            vals_j[static_cast<size_t>(mi)] = r.eco_equity_jain_fp;
        }
        std::string suf = dists[static_cast<size_t>(t.di)].code + "_" + envs[static_cast<size_t>(t.vi)].code + "_" + harvs[static_cast<size_t>(t.hi)].code;
        std::string t1 = "E5 Bio " + dists[static_cast<size_t>(t.di)].code + " " + envs[static_cast<size_t>(t.vi)].code + " " + harvs[static_cast<size_t>(t.hi)].code;
        std::string t2 = "E5 Jain " + dists[static_cast<size_t>(t.di)].code + " " + envs[static_cast<size_t>(t.vi)].code + " " + harvs[static_cast<size_t>(t.hi)].code;
        return {{
            {"E5", "day010i_E5_bio_" + suf + ".svg", t1, render_bar_svg(t1, "Total biomass M0..M4", {"M0", "M1", "M2", "M3", "M4"}, vals_b, "fp")},
            {"E5", "day010i_E5_jain_" + suf + ".svg", t2, render_bar_svg(t2, "Jain equity M0..M4", {"M0", "M1", "M2", "M3", "M4"}, vals_j, "fp")},
        }};
    });
    for (const auto& pair : e5_svgs) {
        ctx.write_svg(pair[0].fam, pair[0].file, pair[0].title, pair[0].body);
        ctx.write_svg(pair[1].fam, pair[1].file, pair[1].title, pair[1].body);
    }
    ctx.record_stage("S59", "svg_eco_and_strategies", secs_since(t0), static_cast<int>(e4_svgs.size() + e5_svgs.size() * 2));

    // S60: E6 SVGs (256)
    t0 = std::chrono::steady_clock::now();
    struct E6Task { int vi, ci, ei, isub; };
    std::vector<E6Task> e6_tasks;
    const int init_sub[4] = {0, 1, 4, 7};
    for (int vi = 0; vi < 4; ++vi)
        for (int ci = 0; ci < 4; ++ci)
            for (int ei = 0; ei < N_ECOS; ++ei)
                for (int isub = 0; isub < 4; ++isub) e6_tasks.push_back({vi, ci, ei, isub});
    auto e6_svgs = parallel_map(e6_tasks, ctx.workers, [&](const E6Task& t) -> SvgSpec {
        const int d_ids[4] = {0, 2, 5, 7};
        std::vector<std::vector<int64_t>> grid(4, std::vector<int64_t>(5));
        for (int ri = 0; ri < 4; ++ri) {
            for (int mi = 0; mi < 5; ++mi) {
                grid[static_cast<size_t>(ri)][static_cast<size_t>(mi)] =
                    run_ecosystem_sim(default_sim_params(d_ids[ri], t.vi, mi, t.ci, 1, init_sub[t.isub])).eco[static_cast<size_t>(t.ei)].final_biomass_fp / 1000;
            }
        }
        std::string title = "E6 " + ecos[static_cast<size_t>(t.ei)].code + " " + envs[static_cast<size_t>(t.vi)].code + " " + conns[static_cast<size_t>(t.ci)].code + " " + inits[static_cast<size_t>(init_sub[t.isub])].code;
        std::string file = "day010i_E6_mat_" + ecos[static_cast<size_t>(t.ei)].code + "_" + envs[static_cast<size_t>(t.vi)].code + "_" + conns[static_cast<size_t>(t.ci)].code + "_" + inits[static_cast<size_t>(init_sub[t.isub])].code + ".svg";
        return {"E6", file, title, render_heatmap_svg(title, "Biomass (x1000) Dist x Strat", {"D0", "D2", "D5", "D7"}, {"M0", "M1", "M2", "M3", "M4"}, grid, 100, 3500)};
    });
    for (const auto& s : e6_svgs) ctx.write_svg(s.fam, s.file, s.title, s.body);
    ctx.record_stage("S60", "svg_factorial_matrices", secs_since(t0), static_cast<int>(e6_svgs.size()));

    // S61: E7 (128) + E8 (176) = 304 SVGs
    t0 = std::chrono::steady_clock::now();
    int cnt61 = 0;
    for (size_t sid = 0; sid < sents.size(); ++sid) {
        for (int e = 0; e < N_ECOS; ++e) {
            std::vector<int64_t> means(5);
            for (int mi = 0; mi < 5; ++mi) {
                int64_t mu = 0, lo = 0, hi = 0;
                ci95_fp(grid_eco[sid][static_cast<size_t>(mi)][static_cast<size_t>(e)], mu, lo, hi);
                means[static_cast<size_t>(mi)] = mu;
            }
            char title_buf[96], file_buf[96], sub_buf[64];
            std::snprintf(title_buf, sizeof(title_buf), "E7 CRN SN%02zu %s", sid + 1, ecos[static_cast<size_t>(e)].code.c_str());
            std::snprintf(file_buf, sizeof(file_buf), "day010i_E7_crn_sn%02zu_%s.svg", sid + 1, ecos[static_cast<size_t>(e)].code.c_str());
            std::snprintf(sub_buf, sizeof(sub_buf), "CRN mean (%d reps) M0..M4", n_reps);
            ctx.write_svg("E7", file_buf, title_buf, render_bar_svg(title_buf, sub_buf, {"M0", "M1", "M2", "M3", "M4"}, means, "fp"));
            cnt61++;
        }
    }
    struct E8Task { int di, ci, mi, extra; };
    std::vector<E8Task> e8_tasks;
    for (int di = 0; di < 8; ++di) {
        for (int ci = 0; ci < 4; ++ci)
            for (int mi = 0; mi < 5; ++mi) e8_tasks.push_back({di, ci, mi, 0});
        for (int extra = 0; extra < 2; ++extra) e8_tasks.push_back({di, 3, 4, extra + 1});
    }
    auto e8_svgs = parallel_map(e8_tasks, ctx.workers, [&](const E8Task& t) -> SvgSpec {
        SimResult r = run_ecosystem_sim(default_sim_params(t.di, t.extra % 4, t.mi, t.ci, 1, 0));
        std::vector<int64_t> vals{r.eco[0].primary_metric_fp, r.eco[1].primary_metric_fp, r.eco[2].primary_metric_fp, r.eco[3].primary_metric_fp};
        std::string title = "E8 Metrics " + dists[static_cast<size_t>(t.di)].code + " " + conns[static_cast<size_t>(t.ci)].code + " " + strats[static_cast<size_t>(t.mi)].code + " x" + std::to_string(t.extra);
        std::string file = "day010i_E8_met_" + dists[static_cast<size_t>(t.di)].code + "_" + conns[static_cast<size_t>(t.ci)].code + "_" + strats[static_cast<size_t>(t.mi)].code + "_" + std::to_string(t.extra) + ".svg";
        return {"E8", file, title, render_bar_svg(title, "Per-ecosystem primary metric", {"MANG", "SEAG", "CORAL", "FOR"}, vals, "fp")};
    });
    for (const auto& s : e8_svgs) {
        ctx.write_svg(s.fam, s.file, s.title, s.body);
        cnt61++;
    }
    ctx.record_stage("S61", "svg_ensemble_and_metrics", secs_since(t0), cnt61);

    // S62: Gallery HTML
    t0 = std::chrono::steady_clock::now();
    m.bad_xml_count = ctx.bad_xml_count;
    m.max_svg_bytes = ctx.max_svg_bytes;
    m.broken_links = ctx.build_gallery_html();
    ctx.write_csv("S62", "s62_gallery_audit.csv", {"svg_count", "bad_xml", "max_svg_bytes", "broken_links"}, {{
        std::to_string(ctx.svg_catalog.size()), std::to_string(m.bad_xml_count), std::to_string(m.max_svg_bytes), std::to_string(m.broken_links),
    }}, "stage_csv");
    ctx.record_stage("S62", "gallery_and_audit", secs_since(t0), 2);

    // S63: Workers parity
    t0 = std::chrono::steady_clock::now();
    char h1[32], h2[32], h4[32];
    std::snprintf(h1, sizeof(h1), "%016llx", static_cast<unsigned long long>(worker_hashes[0]));
    std::snprintf(h2, sizeof(h2), "%016llx", static_cast<unsigned long long>(worker_hashes[1]));
    std::snprintf(h4, sizeof(h4), "%016llx", static_cast<unsigned long long>(worker_hashes[2]));
    ctx.write_csv("S63", "s63_workers_parity.csv", {"h1", "h2", "h4", "parity_ok", "repeat_ok"}, {{
        h1, h2, h4, bstr(worker_hashes[0] == worker_hashes[1] && worker_hashes[1] == worker_hashes[2]), bstr(repeat_identical),
    }}, "stage_csv");
    ctx.record_stage("S63", "workers_parity", secs_since(t0), 1);

    // S64: Criteria & vacuous flags
    t0 = std::chrono::steady_clock::now();
    if (m.negative_states > 0 || m.range_viol > 0) ctx.vacuous_flags.push_back("non_finite_or_negative_state");
    if (m.broken_links > 0 || m.bad_xml_count > 0) ctx.vacuous_flags.push_back("broken_gallery_or_bad_xml");
    if (m.total_scenarios == 0) ctx.vacuous_flags.push_back("empty_scenarios");
    std::string flags_str = "none";
    if (!ctx.vacuous_flags.empty()) {
        flags_str.clear();
        for (size_t i = 0; i < ctx.vacuous_flags.size(); ++i) {
            if (i > 0) flags_str.push_back(';');
            flags_str += ctx.vacuous_flags[i];
        }
    }
    ctx.write_csv("S64", "s64_criteria_summary.csv", {"total_scenarios", "svg_files", "csv_files", "vacuous_flags", "det_csv_fnv1a", "det_svg_fnv1a"}, {{
        std::to_string(m.total_scenarios), std::to_string(ctx.svg_catalog.size()), std::to_string(ctx.csv_count + 1),
        flags_str, ctx.combined_csv_hash_hex(), ctx.combined_svg_hash_hex(),
    }}, "stage_csv");
    ctx.record_stage("S64", "criteria_and_vacuous", secs_since(t0), 2);
}

} // namespace nawasagara
