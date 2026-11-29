//! Stages S39..S64: 8 strategies, 16,384 factorial grid, CRN 32x128, 1,184 SVGs, gallery, and audit.

use crate::config::{
    CONNECTIVITIES, ECOSYSTEMS, ENV_REGIMES, INTRO_PATTERNS, N_ECOS, N_STEPS, RESPONSE_TIMES,
    SENTINELS_10J, STRATEGIES, SURVEILLANCES,
};
use crate::io::{RunContext, SharedMetrics10j};
use crate::model::{run_biosecurity_sim, SimParams10j};
use crate::rng::{parallel_map, sample_crn_shock};
use crate::scenario::{build_factorial_jobs, run_factorial, write_scenario_batch};
use crate::stats::{ci95_fp, fmt_fp4, max64};
use crate::svg::{render_bar_svg, render_heatmap_svg, render_series_svg};
use std::time::Instant;

struct SvgSpec {
    fam: String,
    file: String,
    title: String,
    body: String,
}

pub fn run_groups_eg(
    ctx: &mut RunContext,
    m: &mut SharedMetrics10j,
    worker_hashes: [u64; 3],
    repeat_identical: bool,
) {
    // S39: 8 biosecurity strategies
    let t = Instant::now();
    let s39_rows: Vec<Vec<String>> = STRATEGIES
        .iter()
        .map(|s| {
            vec![
                s.code.into(),
                s.name.into(),
                fmt_fp4(s.budget_cost_fp),
                fmt_fp4(s.pathway_block_fp),
                fmt_fp4(s.quarantine_fp),
                fmt_fp4(s.removal_eff_fp),
                fmt_fp4(s.corridor_clamp_fp),
                fmt_fp4(s.habitat_resist_fp),
                fmt_fp4(s.surv_boost_fp),
                fmt_fp4(s.nontarget_risk_fp),
            ]
        })
        .collect();
    ctx.write_csv(
        "S39",
        "s39_strategies_8.csv",
        &[
            "strat_id",
            "name",
            "budget",
            "pathway_block",
            "quarantine",
            "removal",
            "corridor_clamp",
            "habitat_resist",
            "surv_boost",
            "nontarget_risk",
        ],
        &s39_rows,
        "stage_csv",
    );
    ctx.record_stage("S39", "strategies_8", t.elapsed().as_secs_f64(), 1);

    // S40: Budget audit
    let t = Instant::now();
    let s40_rows: Vec<Vec<String>> = STRATEGIES[1..]
        .iter()
        .map(|s| {
            vec![
                s.code.into(),
                fmt_fp4(s.budget_cost_fp),
                format!("{}", s.budget_cost_fp == 1_200_000),
            ]
        })
        .collect();
    ctx.write_csv(
        "S40",
        "s40_budget_audit.csv",
        &["strat_id", "budget", "eq_120"],
        &s40_rows,
        "stage_csv",
    );
    ctx.record_stage("S40", "budget_audit", t.elapsed().as_secs_f64(), 1);

    // S41: Factorial job generator (16,384)
    let t = Instant::now();
    let jobs = build_factorial_jobs(ctx.small);
    ctx.write_csv(
        "S41",
        "s41_job_generator.csv",
        &["scale", "total_jobs"],
        &[vec![
            if ctx.small { "small" } else { "full" }.into(),
            format!("{}", jobs.len()),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S41", "job_generator", t.elapsed().as_secs_f64(), 1);

    // S42: Job count check
    let t = Instant::now();
    let expected = if ctx.small {
        4 * 2 * 2 * 2 * 2 * 8
    } else {
        16384
    };
    ctx.write_csv(
        "S42",
        "s42_job_count_check.csv",
        &["expected", "actual", "match"],
        &[vec![
            format!("{expected}"),
            format!("{}", jobs.len()),
            format!("{}", jobs.len() == expected),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S42", "job_count_check", t.elapsed().as_secs_f64(), 1);

    // S43: Parallel deterministic execution
    let t = Instant::now();
    let recs = run_factorial(&jobs, ctx.workers);
    m.total_scenarios = recs.len();
    let n_recs = max64(1, recs.len() as i64);
    let mut sum_est = 0i64;
    let mut sum_det = 0i64;
    let mut sum_imp = 0i64;
    for r in &recs {
        sum_est += r.est_prob_fp;
        sum_det += r.det_step_fp;
        sum_imp += r.native_impact_fp;
    }
    m.mean_est_prob_fp = sum_est / n_recs;
    m.mean_det_step_fp = sum_det / n_recs;
    m.mean_native_impact_fp = sum_imp / n_recs;
    ctx.write_csv(
        "S43",
        "s43_parallel_exec.csv",
        &[
            "scenarios",
            "mean_est_prob",
            "mean_detect_step",
            "mean_native_impact",
        ],
        &[vec![
            format!("{}", recs.len()),
            fmt_fp4(m.mean_est_prob_fp),
            fmt_fp4(m.mean_det_step_fp),
            fmt_fp4(m.mean_native_impact_fp),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S43", "parallel_exec", t.elapsed().as_secs_f64(), 1);

    // S44: Write 16,384 scenario CSVs
    let t = Instant::now();
    write_scenario_batch(ctx, &recs);
    ctx.record_stage(
        "S44",
        "write_scenario_csvs",
        t.elapsed().as_secs_f64(),
        recs.len(),
    );

    // S45: Aggregates by introduction pattern
    let t = Instant::now();
    let mut intro_est = [0i64; 8];
    let mut intro_cnt = [0i64; 8];
    for r in &recs {
        intro_est[r.pi] += r.est_prob_fp;
        intro_cnt[r.pi] += 1;
    }
    let s45_rows: Vec<Vec<String>> = (0..8)
        .map(|pi| {
            vec![
                INTRO_PATTERNS[pi].code.into(),
                format!("{}", intro_cnt[pi]),
                fmt_fp4(intro_est[pi] / max64(1, intro_cnt[pi])),
            ]
        })
        .collect();
    ctx.write_csv(
        "S45",
        "s45_intro_aggregates.csv",
        &["intro_id", "count", "mean_est_prob"],
        &s45_rows,
        "stage_csv",
    );
    ctx.record_stage("S45", "intro_aggregates", t.elapsed().as_secs_f64(), 1);

    // S46: Strategy comparison across all 16,384 scenarios
    let t = Instant::now();
    let (mut s_est, mut s_det, mut s_imp, mut s_non, mut s_cost, mut s_cnt) = (
        [0i64; 8], [0i64; 8], [0i64; 8], [0i64; 8], [0i64; 8], [0i64; 8],
    );
    for r in &recs {
        s_est[r.bi] += r.est_prob_fp;
        s_det[r.bi] += r.det_step_fp;
        s_imp[r.bi] += r.native_impact_fp;
        s_non[r.bi] += r.nontarget_impact_fp;
        s_cost[r.bi] += r.action_cost_fp;
        s_cnt[r.bi] += 1;
    }
    let s46_rows: Vec<Vec<String>> = (0..8)
        .map(|bi| {
            let c = max64(1, s_cnt[bi]);
            vec![
                STRATEGIES[bi].code.into(),
                fmt_fp4(s_est[bi] / c),
                fmt_fp4(s_det[bi] / c),
                fmt_fp4(s_imp[bi] / c),
                fmt_fp4(s_non[bi] / c),
                fmt_fp4(s_cost[bi] / c),
            ]
        })
        .collect();
    ctx.write_csv(
        "S46",
        "s46_strategy_comparison.csv",
        &[
            "strat_id",
            "mean_est_prob",
            "mean_detect_step",
            "mean_native_impact",
            "mean_nontarget",
            "mean_cost",
        ],
        &s46_rows,
        "stage_csv",
    );
    ctx.record_stage("S46", "strategy_comparison", t.elapsed().as_secs_f64(), 1);

    // S47: Ecosystem trade-offs + per-ecosystem summary CSVs
    let t = Instant::now();
    let mut eco_nat_sum = [0i64; N_ECOS];
    let mut eco_inv_sum = [0i64; N_ECOS];
    for r in &recs {
        for e in 0..N_ECOS {
            eco_nat_sum[e] += r.eco_native_final[e];
            eco_inv_sum[e] += r.eco_inv_peak[e];
        }
    }
    let mut s47_rows = Vec::new();
    for e in 0..N_ECOS {
        let mn = eco_nat_sum[e] / n_recs;
        let mi = eco_inv_sum[e] / n_recs;
        s47_rows.push(vec![
            ECOSYSTEMS[e].code.into(),
            ECOSYSTEMS[e].target_name.into(),
            fmt_fp4(mn),
            fmt_fp4(mi),
        ]);
        ctx.write_csv(
            "S47",
            &format!(
                "ecosystems/{}/summary_{}.csv",
                ECOSYSTEMS[e].slug, ECOSYSTEMS[e].slug
            ),
            &[
                "eco",
                "scenarios",
                "mean_native_final",
                "mean_inv_peak",
                "target_metric",
            ],
            &[vec![
                ECOSYSTEMS[e].code.into(),
                format!("{}", recs.len()),
                fmt_fp4(mn),
                fmt_fp4(mi),
                ECOSYSTEMS[e].target_name.into(),
            ]],
            "eco_csv",
        );
    }
    ctx.write_csv(
        "S47",
        "s47_ecosystem_tradeoffs.csv",
        &["eco", "target_metric", "mean_native_final", "mean_inv_peak"],
        &s47_rows,
        "stage_csv",
    );
    ctx.record_stage(
        "S47",
        "ecosystem_tradeoffs",
        t.elapsed().as_secs_f64(),
        1 + N_ECOS,
    );

    // S48: Factorial manifest
    let t = Instant::now();
    ctx.write_csv(
        "S48",
        "s48_factorial_manifest.csv",
        &["total_scenarios", "master_csv", "mean_est_prob"],
        &[vec![
            format!("{}", recs.len()),
            "large_s48_all_16384.csv".into(),
            fmt_fp4(m.mean_est_prob_fp),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S48", "factorial_manifest", t.elapsed().as_secs_f64(), 1);

    // Group F: CRN & Sensitivity (S49-S56)
    // S49: 32 sentinels x 2 traces (B0 vs B7) = 64 trace CSVs
    let t = Instant::now();
    let mut sn_rows = Vec::new();
    for (sid, tup) in SENTINELS_10J.iter().enumerate() {
        for bi in [0usize, 7usize] {
            let mut p = SimParams10j::default_for(tup[0], tup[1], tup[2], tup[3], tup[4], bi);
            p.record_trace = true;
            let r = run_biosecurity_sim(p);
            let tr = r.trace.as_ref().unwrap();
            let t_rows: Vec<Vec<String>> = (0..N_STEPS)
                .map(|step| {
                    vec![
                        format!("{step}"),
                        fmt_fp4(tr.total_native_fp[step]),
                        fmt_fp4(tr.total_invader_fp[step]),
                        fmt_fp4(tr.eco_invader_fp[0][step]),
                        fmt_fp4(tr.eco_invader_fp[1][step]),
                        fmt_fp4(tr.eco_invader_fp[2][step]),
                        fmt_fp4(tr.eco_invader_fp[3][step]),
                    ]
                })
                .collect();
            ctx.write_csv(
                "S49",
                &format!("traces/tr_sn{:02}_{}.csv", sid + 1, STRATEGIES[bi].code),
                &[
                    "step",
                    "total_native",
                    "total_invader",
                    "mangrove_inv",
                    "seagrass_inv",
                    "coral_inv",
                    "forest_inv",
                ],
                &t_rows,
                "trace_csv",
            );
            if bi == 0 {
                sn_rows.push(vec![
                    format!("SN{:02}", sid + 1),
                    INTRO_PATTERNS[tup[0]].code.into(),
                    fmt_fp4(r.total_invader_fp),
                ]);
            }
        }
    }
    ctx.write_csv(
        "S49",
        "s49_sentinels_overview.csv",
        &["sentinel", "intro_id", "b0_total_inv"],
        &sn_rows,
        "stage_csv",
    );
    ctx.record_stage("S49", "sentinels_and_traces", t.elapsed().as_secs_f64(), 65);

    // S50: CRN Ensemble (32 sentinels x 128 reps x 8 strategies = 32,768 evals)
    let t = Instant::now();
    let n_reps = if ctx.small { 32 } else { 128 };
    m.crn_reps = n_reps;
    let mut crn_tasks = Vec::with_capacity(SENTINELS_10J.len() * n_reps);
    for sid in 0..SENTINELS_10J.len() {
        for rep in 0..n_reps {
            crn_tasks.push((sid, rep));
        }
    }
    let crn_outs = parallel_map(&crn_tasks, ctx.workers, |&(sid, rep)| {
        let tup = SENTINELS_10J[sid];
        let sh = sample_crn_shock(sid, rep);
        let mut inv_tot = [0i64; 8];
        let mut eco_inv = [[0i64; N_ECOS]; 8];
        for bi in 0..8 {
            let mut p = SimParams10j::default_for(tup[0], tup[1], tup[2], tup[3], tup[4], bi);
            p.intro_mult_fp = sh.intro_mult_fp;
            p.spread_mult_fp = sh.spread_mult_fp;
            p.detect_shift_fp = sh.detect_shift_fp;
            let r = run_biosecurity_sim(p);
            inv_tot[bi] = r.total_invader_fp;
            for e in 0..N_ECOS {
                eco_inv[bi][e] = r.eco[e].invader_peak_fp;
            }
        }
        (sid, rep, inv_tot, eco_inv)
    });
    ctx.write_csv(
        "S50",
        "s50_crn_ensemble.csv",
        &["sentinels", "strategies", "reps", "total_evals"],
        &[vec![
            format!("{}", SENTINELS_10J.len()),
            "8".into(),
            format!("{n_reps}"),
            format!("{}", crn_outs.len() * 8),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S50", "crn_ensemble", t.elapsed().as_secs_f64(), 1);

    // S51: CRN 95% CI
    let t = Instant::now();
    let mut grid_inv = vec![vec![vec![0i64; n_reps]; 8]; SENTINELS_10J.len()];
    let mut grid_eco = vec![vec![vec![vec![0i64; n_reps]; N_ECOS]; 8]; SENTINELS_10J.len()];
    for &(sid, rep, inv_tot, eco_inv) in &crn_outs {
        for bi in 0..8 {
            grid_inv[sid][bi][rep] = inv_tot[bi];
            for e in 0..N_ECOS {
                grid_eco[sid][bi][e][rep] = eco_inv[bi][e];
            }
        }
    }
    let mut s51_rows = Vec::with_capacity(SENTINELS_10J.len() * 8);
    for sid in 0..SENTINELS_10J.len() {
        for bi in 0..8 {
            let (mu, lo, hi) = ci95_fp(&grid_inv[sid][bi]);
            s51_rows.push(vec![
                format!("SN{:02}", sid + 1),
                STRATEGIES[bi].code.into(),
                fmt_fp4(mu),
                fmt_fp4(lo),
                fmt_fp4(hi),
            ]);
        }
    }
    ctx.write_csv(
        "S51",
        "s51_crn_ci95.csv",
        &["sentinel", "strat_id", "mean_inv", "ci95_lo", "ci95_hi"],
        &s51_rows,
        "stage_csv",
    );
    ctx.record_stage("S51", "crn_ci95", t.elapsed().as_secs_f64(), 1);

    // S52: CRN Paired contrasts (B1..B7 - B0)
    let t = Instant::now();
    let mut s52_rows = Vec::with_capacity(SENTINELS_10J.len() * 7);
    let mut sum_diff = 0i64;
    for sid in 0..SENTINELS_10J.len() {
        for bi in 1..8 {
            let diffs: Vec<i64> = (0..n_reps)
                .map(|rep| grid_inv[sid][bi][rep] - grid_inv[sid][0][rep])
                .collect();
            let (mu, lo, hi) = ci95_fp(&diffs);
            if bi == 7 {
                sum_diff += mu;
            }
            s52_rows.push(vec![
                format!("SN{:02}", sid + 1),
                STRATEGIES[bi].code.into(),
                fmt_fp4(mu),
                fmt_fp4(lo),
                fmt_fp4(hi),
            ]);
        }
    }
    m.crn_paired_diff_fp = sum_diff / (SENTINELS_10J.len() as i64);
    ctx.write_csv(
        "S52",
        "s52_crn_paired_contrasts.csv",
        &["sentinel", "strat_vs_b0", "mean_diff", "ci95_lo", "ci95_hi"],
        &s52_rows,
        "stage_csv",
    );
    ctx.record_stage("S52", "crn_paired_contrasts", t.elapsed().as_secs_f64(), 1);

    // S53..S56 sensitivities & convergence
    let t = Instant::now();
    let s53_rows: Vec<Vec<String>> = CONNECTIVITIES
        .iter()
        .map(|c| {
            let r = run_biosecurity_sim(SimParams10j::default_for(6, 1, c.id, 2, 1, 7));
            vec![
                c.code.into(),
                fmt_fp4(r.spread_rate_fp),
                fmt_fp4(r.total_invader_fp),
            ]
        })
        .collect();
    ctx.write_csv(
        "S53",
        "s53_connectivity_sens.csv",
        &["conn_id", "spread_rate", "total_inv"],
        &s53_rows,
        "stage_csv",
    );
    ctx.record_stage("S53", "connectivity_sens", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    let s54_rows: Vec<Vec<String>> = SURVEILLANCES
        .iter()
        .map(|u| {
            let r = run_biosecurity_sim(SimParams10j::default_for(6, 1, 2, u.id, 1, 3));
            vec![
                u.code.into(),
                fmt_fp4(r.mean_detection_step_fp),
                fmt_fp4(r.total_invader_fp),
            ]
        })
        .collect();
    ctx.write_csv(
        "S54",
        "s54_surveillance_sens.csv",
        &["surv_id", "mean_detect_step", "total_inv"],
        &s54_rows,
        "stage_csv",
    );
    ctx.record_stage("S54", "surveillance_sens", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    let s55_rows: Vec<Vec<String>> = RESPONSE_TIMES
        .iter()
        .map(|l| {
            let r = run_biosecurity_sim(SimParams10j::default_for(6, 1, 2, 2, l.id, 3));
            vec![
                l.code.into(),
                format!("{}", l.lag_steps),
                fmt_fp4(r.total_invader_fp),
            ]
        })
        .collect();
    ctx.write_csv(
        "S55",
        "s55_response_time_sens.csv",
        &["resp_id", "lag_steps", "total_inv"],
        &s55_rows,
        "stage_csv",
    );
    ctx.record_stage("S55", "response_time_sens", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    let s56_rows: Vec<Vec<String>> = [16usize, 32, 64, 128]
        .iter()
        .map(|&ns| {
            let k = ns.min(n_reps);
            let (_, lo, hi) = ci95_fp(&grid_inv[7][7][..k]);
            vec![format!("{k}"), fmt_fp4(hi - lo)]
        })
        .collect();
    ctx.write_csv(
        "S56",
        "s56_convergence.csv",
        &["n_reps", "ci95_width"],
        &s56_rows,
        "stage_csv",
    );
    ctx.record_stage("S56", "convergence", t.elapsed().as_secs_f64(), 1);

    // Group G: Visualizations (1,184 SVGs across E1..E8) & Audit (S57-S64)
    // S57: E1 (16) + E2 (64) = 80 SVGs
    let t = Instant::now();
    let mut e12_tasks = Vec::new();
    for ei in 0..N_ECOS {
        for vi in 0..4 {
            e12_tasks.push((true, ei, vi, 0));
            for ci in 0..4 {
                e12_tasks.push((false, ei, vi, ci));
            }
        }
    }
    let e12_svgs = parallel_map(&e12_tasks, ctx.workers, |&(is_e1, ei, vi, ci)| {
        if is_e1 {
            let mut vals = [0i64; 8];
            for bi in 0..8 {
                vals[bi] = run_biosecurity_sim(SimParams10j::default_for(ei + 1, vi, 2, 2, 1, bi))
                    .eco[ei]
                    .invader_peak_fp;
            }
            let title = format!("E1 {} {}", ECOSYSTEMS[ei].code, ENV_REGIMES[vi].code);
            SvgSpec {
                fam: "E1".into(),
                file: format!(
                    "day010j_E1_path_{}_{}.svg",
                    ECOSYSTEMS[ei].code, ENV_REGIMES[vi].code
                ),
                title: title.clone(),
                body: render_bar_svg(
                    &title,
                    "Invader peak B0..B7",
                    &["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"],
                    &vals,
                    "fp",
                ),
            }
        } else {
            let mut vals = [0i64; 4];
            for ui in 0..4 {
                vals[ui] = run_biosecurity_sim(SimParams10j::default_for(ei + 1, vi, ci, ui, 1, 7))
                    .spread_rate_fp;
            }
            let title = format!(
                "E2 Spread {} {} {}",
                ECOSYSTEMS[ei].code, ENV_REGIMES[vi].code, CONNECTIVITIES[ci].code
            );
            SvgSpec {
                fam: "E2".into(),
                file: format!(
                    "day010j_E2_spr_{}_{}_{}.svg",
                    ECOSYSTEMS[ei].code, ENV_REGIMES[vi].code, CONNECTIVITIES[ci].code
                ),
                title: title.clone(),
                body: render_bar_svg(
                    &title,
                    "Spread rate U0..U3",
                    &["U0", "U1", "U2", "U3"],
                    &vals,
                    "fp",
                ),
            }
        }
    });
    for s in e12_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage(
        "S57",
        "svg_pathways_and_spread",
        t.elapsed().as_secs_f64(),
        80,
    );

    // S58: E3 (128 SVGs: 8 intro x 4 env x 4 surv)
    let t = Instant::now();
    let mut e3_tasks = Vec::with_capacity(128);
    for pi in 0..8 {
        for vi in 0..4 {
            for ui in 0..4 {
                e3_tasks.push((pi, vi, ui));
            }
        }
    }
    let e3_svgs = parallel_map(&e3_tasks, ctx.workers, |&(pi, vi, ui)| {
        let mut vals = [0i64; 4];
        for li in 0..4 {
            vals[li] = run_biosecurity_sim(SimParams10j::default_for(pi, vi, 2, ui, li, 3))
                .total_invader_fp;
        }
        let title = format!(
            "E3 Detect {} {} {}",
            INTRO_PATTERNS[pi].code, ENV_REGIMES[vi].code, SURVEILLANCES[ui].code
        );
        SvgSpec {
            fam: "E3".into(),
            file: format!(
                "day010j_E3_det_{}_{}_{}.svg",
                INTRO_PATTERNS[pi].code, ENV_REGIMES[vi].code, SURVEILLANCES[ui].code
            ),
            title: title.clone(),
            body: render_bar_svg(
                &title,
                "Total invader by lag L0..L3",
                &["L0", "L1", "L2", "L3"],
                &vals,
                "fp",
            ),
        }
    });
    for s in e3_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage(
        "S58",
        "svg_detection_and_response",
        t.elapsed().as_secs_f64(),
        128,
    );

    // S59: E4 (256 SVGs: 4 eco x 8 intro x 8 strat)
    let t = Instant::now();
    let mut e4_tasks = Vec::with_capacity(256);
    for ei in 0..N_ECOS {
        for pi in 0..8 {
            for bi in 0..8 {
                e4_tasks.push((ei, pi, bi));
            }
        }
    }
    let e4_svgs = parallel_map(&e4_tasks, ctx.workers, |&(ei, pi, bi)| {
        let mut p = SimParams10j::default_for(pi, 1, 2, 2, 1, bi);
        p.record_trace = true;
        let r = run_biosecurity_sim(p);
        let tr = r.trace.as_ref().unwrap();
        let title = format!(
            "E4 {} {} {}",
            ECOSYSTEMS[ei].code, INTRO_PATTERNS[pi].code, STRATEGIES[bi].code
        );
        SvgSpec {
            fam: "E4".into(),
            file: format!(
                "day010j_E4_tr_{}_{}_{}.svg",
                ECOSYSTEMS[ei].code, INTRO_PATTERNS[pi].code, STRATEGIES[bi].code
            ),
            title: title.clone(),
            body: render_series_svg(
                &title,
                "128-step invader trajectory",
                &[&tr.eco_invader_fp[ei]],
                &[ECOSYSTEMS[ei].code],
            ),
        }
    });
    for s in e4_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage(
        "S59",
        "svg_native_impact_traces",
        t.elapsed().as_secs_f64(),
        256,
    );

    // S60: E5 (192) + E6 (256) = 448 SVGs
    let t = Instant::now();
    let mut e5_tasks = Vec::with_capacity(96);
    for pi in 0..8 {
        for vi in 0..4 {
            for ci in [0usize, 2, 3] {
                e5_tasks.push((pi, vi, ci));
            }
        }
    }
    let e5_svgs = parallel_map(&e5_tasks, ctx.workers, |&(pi, vi, ci)| {
        let mut vb = [0i64; 8];
        let mut vn = [0i64; 8];
        for bi in 0..8 {
            let r = run_biosecurity_sim(SimParams10j::default_for(pi, vi, ci, 2, 1, bi));
            vb[bi] = r.total_invader_fp;
            vn[bi] = r.nontarget_impact_fp;
        }
        let suf = format!(
            "{}_{}_{}",
            INTRO_PATTERNS[pi].code, ENV_REGIMES[vi].code, CONNECTIVITIES[ci].code
        );
        let t1 = format!("E5 Inv {suf}");
        let t2 = format!("E5 NonTgt {suf}");
        [
            SvgSpec {
                fam: "E5".into(),
                file: format!("day010j_E5_inv_{suf}.svg"),
                title: t1.clone(),
                body: render_bar_svg(
                    &t1,
                    "Total invader B0..B7",
                    &["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"],
                    &vb,
                    "fp",
                ),
            },
            SvgSpec {
                fam: "E5".into(),
                file: format!("day010j_E5_nontgt_{suf}.svg"),
                title: t2.clone(),
                body: render_bar_svg(
                    &t2,
                    "Non-target collateral B0..B7",
                    &["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"],
                    &vn,
                    "fp",
                ),
            },
        ]
    });
    for pair in e5_svgs {
        for s in pair {
            ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
        }
    }
    let mut e6_tasks = Vec::with_capacity(256);
    for vi in 0..4 {
        for ci in 0..4 {
            for ei in 0..N_ECOS {
                for ui in 0..4 {
                    e6_tasks.push((vi, ci, ei, ui));
                }
            }
        }
    }
    let e6_svgs = parallel_map(&e6_tasks, ctx.workers, |&(vi, ci, ei, ui)| {
        let p_ids = [1usize, 3, 6, 7];
        let mut grid = vec![vec![0i64; 8]; 4];
        for (ri, &pi) in p_ids.iter().enumerate() {
            for bi in 0..8 {
                grid[ri][bi] =
                    run_biosecurity_sim(SimParams10j::default_for(pi, vi, ci, ui, 1, bi)).eco[ei]
                        .invader_peak_fp
                        / 100;
            }
        }
        let title = format!(
            "E6 {} {} {} {}",
            ECOSYSTEMS[ei].code,
            ENV_REGIMES[vi].code,
            CONNECTIVITIES[ci].code,
            SURVEILLANCES[ui].code
        );
        SvgSpec {
            fam: "E6".into(),
            file: format!(
                "day010j_E6_mat_{}_{}_{}_{}.svg",
                ECOSYSTEMS[ei].code,
                ENV_REGIMES[vi].code,
                CONNECTIVITIES[ci].code,
                SURVEILLANCES[ui].code
            ),
            title: title.clone(),
            body: render_heatmap_svg(
                &title,
                "Invader peak (x100) Intro x Strat",
                &["P1", "P3", "P6", "P7"],
                &["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"],
                &grid,
                0,
                5000,
            ),
        }
    });
    for s in e6_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage(
        "S60",
        "svg_strategy_matrices",
        t.elapsed().as_secs_f64(),
        448,
    );

    // S61: E7 (128: 32 sentinels x 4 eco) + E8 (144: 8 intro x 18 combos) = 272 SVGs (total 1,184 SVGs!)
    let t = Instant::now();
    let mut cnt61 = 0usize;
    for sid in 0..SENTINELS_10J.len() {
        for e in 0..N_ECOS {
            let mut means = [0i64; 8];
            for bi in 0..8 {
                let (mu, _, _) = ci95_fp(&grid_eco[sid][bi][e]);
                means[bi] = mu;
            }
            let title = format!("E7 CRN SN{:02} {}", sid + 1, ECOSYSTEMS[e].code);
            let file = format!("day010j_E7_crn_sn{:02}_{}.svg", sid + 1, ECOSYSTEMS[e].code);
            ctx.write_svg(
                "E7",
                &file,
                &title,
                render_bar_svg(
                    &title,
                    &format!("CRN mean ({n_reps} reps) B0..B7"),
                    &["B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7"],
                    &means,
                    "fp",
                ),
            );
            cnt61 += 1;
        }
    }
    let mut e8_tasks = Vec::with_capacity(144);
    for pi in 0..8 {
        for ci in 0..3 {
            for li in 0..3 {
                for bi in [0usize, 7] {
                    e8_tasks.push((pi, ci, li, bi));
                }
            }
        }
    }
    let e8_svgs = parallel_map(&e8_tasks, ctx.workers, |&(pi, ci, li, bi)| {
        let r = run_biosecurity_sim(SimParams10j::default_for(pi, 1, ci, 2, li, bi));
        let vals = [
            r.eco[0].primary_metric_fp,
            r.eco[1].primary_metric_fp,
            r.eco[2].primary_metric_fp,
            r.eco[3].primary_metric_fp,
        ];
        let title = format!(
            "E8 EcoMet {} {} {} {}",
            INTRO_PATTERNS[pi].code,
            CONNECTIVITIES[ci].code,
            RESPONSE_TIMES[li].code,
            STRATEGIES[bi].code
        );
        SvgSpec {
            fam: "E8".into(),
            file: format!(
                "day010j_E8_met_{}_{}_{}_{}.svg",
                INTRO_PATTERNS[pi].code,
                CONNECTIVITIES[ci].code,
                RESPONSE_TIMES[li].code,
                STRATEGIES[bi].code
            ),
            title: title.clone(),
            body: render_bar_svg(
                &title,
                "Per-ecosystem primary metric",
                &["MANG", "SEAG", "CORAL", "FOR"],
                &vals,
                "fp",
            ),
        }
    });
    for s in e8_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
        cnt61 += 1;
    }
    ctx.record_stage(
        "S61",
        "svg_ensemble_and_ecomet",
        t.elapsed().as_secs_f64(),
        cnt61,
    );

    // S62: Gallery HTML & XML audit
    let t = Instant::now();
    m.bad_xml_count = ctx.bad_xml_count;
    m.max_svg_bytes = ctx.max_svg_bytes;
    m.broken_links = ctx.build_gallery_html();
    ctx.write_csv(
        "S62",
        "s62_gallery_audit.csv",
        &["svg_count", "bad_xml", "max_svg_bytes", "broken_links"],
        &[vec![
            format!("{}", ctx.svg_catalog.len()),
            format!("{}", m.bad_xml_count),
            format!("{}", m.max_svg_bytes),
            format!("{}", m.broken_links),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S62", "gallery_and_audit", t.elapsed().as_secs_f64(), 2);

    // S63: Workers parity
    let t = Instant::now();
    ctx.write_csv(
        "S63",
        "s63_workers_parity.csv",
        &["h1", "h2", "h4", "parity_ok", "repeat_ok"],
        &[vec![
            format!("{:016x}", worker_hashes[0]),
            format!("{:016x}", worker_hashes[1]),
            format!("{:016x}", worker_hashes[2]),
            format!(
                "{}",
                worker_hashes[0] == worker_hashes[1] && worker_hashes[1] == worker_hashes[2]
            ),
            format!("{repeat_identical}"),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S63", "workers_parity", t.elapsed().as_secs_f64(), 1);

    // S64: Criteria & vacuous flags
    let t = Instant::now();
    if m.negative_states > 0 || m.range_viol > 0 {
        ctx.vacuous_flags
            .push("non_finite_or_negative_state".into());
    }
    if m.broken_links > 0 || m.bad_xml_count > 0 {
        ctx.vacuous_flags.push("broken_gallery_or_bad_xml".into());
    }
    if m.total_scenarios == 0 {
        ctx.vacuous_flags.push("empty_scenarios".into());
    }
    let flags_str = if ctx.vacuous_flags.is_empty() {
        "none".into()
    } else {
        ctx.vacuous_flags.join(";")
    };
    ctx.write_csv(
        "S64",
        "s64_criteria_summary.csv",
        &[
            "total_scenarios",
            "svg_files",
            "csv_files",
            "vacuous_flags",
            "det_csv_fnv1a",
            "det_svg_fnv1a",
        ],
        &[vec![
            format!("{}", m.total_scenarios),
            format!("{}", ctx.svg_catalog.len()),
            format!("{}", ctx.csv_count + 1),
            flags_str,
            ctx.combined_csv_hash_hex(),
            ctx.combined_svg_hash_hex(),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S64", "criteria_and_vacuous", t.elapsed().as_secs_f64(), 2);
}
