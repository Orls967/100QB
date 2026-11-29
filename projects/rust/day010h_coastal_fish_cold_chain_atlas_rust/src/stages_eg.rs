//! Stages S39-S64 (Groups E-G): 15,360 Grid, 32x128 CRN Ensemble, 1,088 SVGs, and Audit.

use std::time::Instant;

use crate::config::{
    AMBIENT_PATTERNS, CAP_DISRUPTS, CATCH_PATTERNS, COLD_PACKAGES, DEMAND_PATTERNS, DISPATCH_POLICIES, EQUAL_BUDGET_CAP, N_DISTRICTS,
    N_STEPS,
};
use crate::io::{RunContext, SharedMetrics10h};
use crate::network::TelukNetwork;
use crate::rng::{parallel_map, sample_crn_shock};
use crate::scenario::{build_factorial_jobs, run_factorial, write_scenario_batch, ScenarioRecord10h};
use crate::sim::{run_cold_chain_sim, RoutingCache, SimParams10h};
use crate::stats::{ci95, gini_coeff, jain_equity, mean, median_iqr, sd, se};
use crate::svg::{render_bar_svg, render_ci_svg, render_heatmap_svg, render_network_svg, render_timeline_svg};

// 32 deterministic sentinel indices: (ci, ai, ki, di, pi, wi)
pub const SENTINELS_10H: [[usize; 6]; 32] = [
    [0, 0, 0, 0, 0, 0],
    [1, 1, 0, 1, 0, 3],
    [2, 2, 0, 1, 1, 4],
    [3, 2, 0, 2, 2, 5],
    [4, 3, 0, 3, 0, 6],
    [5, 1, 0, 1, 1, 1],
    [6, 2, 0, 2, 2, 4],
    [7, 3, 0, 3, 1, 7],
    [1, 1, 1, 1, 0, 1],
    [2, 2, 1, 1, 1, 4],
    [3, 3, 1, 2, 2, 5],
    [6, 2, 1, 3, 2, 6],
    [7, 3, 1, 3, 1, 7],
    [2, 2, 2, 1, 0, 3],
    [4, 3, 2, 2, 1, 4],
    [6, 2, 2, 3, 2, 6],
    [7, 3, 2, 3, 1, 7],
    [1, 1, 3, 1, 2, 3],
    [3, 2, 3, 2, 1, 4],
    [6, 2, 3, 3, 2, 6],
    [7, 3, 3, 3, 0, 7],
    [2, 2, 4, 1, 2, 3],
    [3, 2, 4, 2, 1, 4],
    [4, 3, 4, 3, 2, 5],
    [5, 1, 4, 1, 0, 2],
    [6, 2, 4, 2, 2, 6],
    [7, 3, 4, 3, 2, 7],
    [6, 3, 0, 3, 1, 4],
    [6, 3, 4, 3, 2, 4],
    [7, 2, 0, 2, 0, 1],
    [7, 2, 4, 2, 2, 1],
    [5, 3, 4, 3, 2, 7],
];

fn s_f(v: f64) -> String {
    format!("{v:.6}")
}
fn s_i<T: std::fmt::Display>(v: T) -> String {
    format!("{v}")
}

fn aggregate_row(g_type: &str, g_val: &str, sub: &[&ScenarioRecord10h]) -> Vec<String> {
    let n = sub.len();
    let fill: Vec<f64> = sub.iter().map(|r| r.fill_rate_pct).collect();
    let spoil: Vec<f64> = sub.iter().map(|r| r.spoil_pct).collect();
    let qual: Vec<f64> = sub.iter().map(|r| r.mean_arrival_quality).collect();
    let exp: Vec<f64> = sub.iter().map(|r| r.mean_exposure_ch).collect();
    let trv: Vec<f64> = sub.iter().map(|r| r.mean_travel_hr).collect();
    let disp: Vec<f64> = sub.iter().map(|r| r.disparity_pct).collect();
    let jn: Vec<f64> = sub.iter().map(|r| r.jain_district).collect();
    let (med_fill, iqr_fill) = median_iqr(&fill);
    vec![
        g_type.into(),
        g_val.into(),
        s_i(n),
        s_f(mean(&fill)),
        s_f(med_fill),
        s_f(iqr_fill),
        s_f(mean(&spoil)),
        s_f(mean(&qual)),
        s_f(mean(&exp)),
        s_f(mean(&trv)),
        s_f(mean(&disp)),
        s_f(mean(&jn)),
    ]
}

pub fn run_groups_eg(ctx: &mut RunContext, net: &TelukNetwork, m: &mut SharedMetrics10h, worker_hashes: [u64; 3], repeat_identical: bool) {
    m.worker_hashes = worker_hashes;
    m.repeat_identical = repeat_identical;
    let rc_open = RoutingCache::build(net, None);
    let rc_cut10 = RoutingCache::build(net, Some(10));

    // Group E: S39-S48 Packages & 15,360 Grid
    let t39 = Instant::now();
    let pkg_rows: Vec<Vec<String>> = COLD_PACKAGES
        .iter()
        .map(|k| {
            vec![
                k.code.into(),
                k.name.into(),
                s_f(k.cost_units),
                s_f(k.transit_k),
                s_f(k.ice_offset_c),
                s_f(k.hub_backup_frac),
            ]
        })
        .collect();
    ctx.write_csv(
        "S39",
        "out/s39_cold_packages.csv",
        &["pkg_id", "name", "cost_units", "transit_k", "ice_offset_c", "hub_backup_frac"],
        &pkg_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S39", "cold_packages", t39.elapsed().as_secs_f64(), 1);

    let t40 = Instant::now();
    let bud_rows: Vec<Vec<String>> = COLD_PACKAGES
        .iter()
        .map(|k| {
            vec![
                k.code.into(),
                s_f(k.cost_units),
                s_f(EQUAL_BUDGET_CAP),
                s_i(k.idx == 0 || (k.cost_units - EQUAL_BUDGET_CAP).abs() < 1e-9),
            ]
        })
        .collect();
    ctx.write_csv(
        "S40",
        "out/s40_budget_audit.csv",
        &["pkg_id", "cost_units", "budget_cap", "within_parity"],
        &bud_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S40", "budget_audit", t40.elapsed().as_secs_f64(), 1);

    let t41 = Instant::now();
    let jobs = build_factorial_jobs(ctx.small);
    ctx.write_csv(
        "S41",
        "out/s41_job_generator.csv",
        &["total_jobs", "catch", "ambient", "pkg", "demand", "dispatch", "cap"],
        &[vec![
            s_i(jobs.len()),
            s_i(CATCH_PATTERNS.len()),
            s_i(AMBIENT_PATTERNS.len()),
            s_i(COLD_PACKAGES.len()),
            s_i(DEMAND_PATTERNS.len()),
            s_i(DISPATCH_POLICIES.len()),
            s_i(CAP_DISRUPTS.len()),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S41", "job_generator", t41.elapsed().as_secs_f64(), 1);

    let t42 = Instant::now();
    let expected = if ctx.small { 4 * 2 * 5 * 2 * 3 * 2 } else { 15360 };
    ctx.write_csv(
        "S42",
        "out/s42_job_count_check.csv",
        &["expected_jobs", "actual_jobs", "match_flag"],
        &[vec![s_i(expected), s_i(jobs.len()), s_i(jobs.len() == expected)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S42", "job_count_check", t42.elapsed().as_secs_f64(), 1);

    let t43 = Instant::now();
    let recs = run_factorial(net, &jobs, ctx.workers);
    let el43 = t43.elapsed().as_secs_f64();
    m.total_scenarios = recs.len();
    m.max_mass_bal_err = recs.iter().map(|r| r.mass_balance_err_kg).fold(0.0, f64::max);
    m.range_viol = recs
        .iter()
        .filter(|r| {
            !r.fill_rate_pct.is_finite()
                || !r.mean_arrival_quality.is_finite()
                || r.mean_arrival_quality < 0.0
                || r.mean_arrival_quality > 100.0
        })
        .count();
    m.mean_fill_pct = mean(&recs.iter().map(|r| r.fill_rate_pct).collect::<Vec<_>>());
    m.mean_spoil_pct = mean(&recs.iter().map(|r| r.spoil_pct).collect::<Vec<_>>());
    m.mean_arrival_q = mean(&recs.iter().map(|r| r.mean_arrival_quality).collect::<Vec<_>>());
    ctx.write_csv(
        "S43",
        "out/s43_parallel_exec.csv",
        &[
            "workers",
            "scenarios",
            "elapsed_sec",
            "mean_fill_pct",
            "mean_spoil_pct",
            "max_mass_err_kg",
        ],
        &[vec![
            s_i(ctx.workers),
            s_i(recs.len()),
            s_f(el43),
            s_f(m.mean_fill_pct),
            s_f(m.mean_spoil_pct),
            format!("{:.2e}", m.max_mass_bal_err),
        ]],
        false,
        false,
        "stage_csv",
    );
    ctx.record_stage("S43", "parallel_exec", el43, 1);

    let t44 = Instant::now();
    write_scenario_batch(ctx, &recs);
    ctx.write_csv(
        "S44",
        "out/s44_scenarios_manifest.csv",
        &["first_id", "last_id", "count"],
        &[vec![s_i(recs[0].sc_num), s_i(recs[recs.len() - 1].sc_num), s_i(recs.len())]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S44", "write_scenario_csvs", t44.elapsed().as_secs_f64(), recs.len() + 1);

    let t45 = Instant::now();
    let all_refs: Vec<&ScenarioRecord10h> = recs.iter().collect();
    let agg_cols = [
        "group_type",
        "group_value",
        "n_scenarios",
        "mean_fill_pct",
        "med_fill_pct",
        "iqr_fill_pct",
        "mean_spoil_pct",
        "mean_arrival_q",
        "mean_exposure_ch",
        "mean_travel_hr",
        "mean_disp_pct",
        "mean_jain",
    ];
    let mut agg_rows = vec![aggregate_row("overall", "ALL", &all_refs)];
    for c in &CATCH_PATTERNS {
        let sub: Vec<&ScenarioRecord10h> = recs.iter().filter(|r| r.ci == c.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("catch", c.code, &sub));
        }
    }
    for a in &AMBIENT_PATTERNS {
        let sub: Vec<&ScenarioRecord10h> = recs.iter().filter(|r| r.ai == a.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("ambient", a.code, &sub));
        }
    }
    for k in &COLD_PACKAGES {
        let sub: Vec<&ScenarioRecord10h> = recs.iter().filter(|r| r.ki == k.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("pkg", k.code, &sub));
        }
    }
    for d in &DEMAND_PATTERNS {
        let sub: Vec<&ScenarioRecord10h> = recs.iter().filter(|r| r.di == d.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("demand", d.code, &sub));
        }
    }
    for p in &DISPATCH_POLICIES {
        let sub: Vec<&ScenarioRecord10h> = recs.iter().filter(|r| r.pi == p.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("dispatch", p.code, &sub));
        }
    }
    for w in &CAP_DISRUPTS {
        let sub: Vec<&ScenarioRecord10h> = recs.iter().filter(|r| r.wi == w.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("cap", w.code, &sub));
        }
    }
    ctx.write_csv(
        "S45",
        "out/s45_regime_aggregates.csv",
        &agg_cols,
        &agg_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S45", "regime_aggregates", t45.elapsed().as_secs_f64(), 1);

    let t46 = Instant::now();
    let mut pkg_comp = Vec::new();
    for w in &CAP_DISRUPTS {
        for k in &COLD_PACKAGES {
            let sub: Vec<&ScenarioRecord10h> = recs.iter().filter(|r| r.wi == w.idx && r.ki == k.idx).collect();
            if !sub.is_empty() {
                pkg_comp.push(aggregate_row(w.code, k.code, &sub));
            }
        }
    }
    ctx.write_csv(
        "S46",
        "out/s46_package_comparison.csv",
        &agg_cols,
        &pkg_comp,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S46", "package_comparison", t46.elapsed().as_secs_f64(), 1);

    let t47 = Instant::now();
    let mut eq_rows = Vec::new();
    for k in &COLD_PACKAGES {
        for p in &DISPATCH_POLICIES {
            let sub: Vec<&ScenarioRecord10h> = recs.iter().filter(|r| r.ki == k.idx && r.pi == p.idx).collect();
            if sub.is_empty() {
                continue;
            }
            let mut df = [0.0f64; N_DISTRICTS];
            for r in &sub {
                for d in 0..N_DISTRICTS {
                    df[d] += r.district_fill_pct[d];
                }
            }
            for d in 0..N_DISTRICTS {
                df[d] /= sub.len() as f64;
            }
            eq_rows.push(vec![
                k.code.into(),
                p.code.into(),
                s_f(df[0]),
                s_f(df[1]),
                s_f(df[2]),
                s_f(df[3]),
                s_f(jain_equity(&df)),
                s_f(gini_coeff(&df)),
            ]);
        }
    }
    ctx.write_csv(
        "S47",
        "out/s47_district_tradeoffs.csv",
        &[
            "pkg_id",
            "dispatch_id",
            "d0_fill_pct",
            "d1_fill_pct",
            "d2_fill_pct",
            "d3_fill_pct",
            "jain",
            "gini",
        ],
        &eq_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S47", "district_tradeoffs", t47.elapsed().as_secs_f64(), 1);

    let t48 = Instant::now();
    let full_rows: Vec<Vec<String>> = recs
        .iter()
        .map(|r| {
            vec![
                format!("sc_{:05}", r.sc_num),
                CATCH_PATTERNS[r.ci].code.into(),
                AMBIENT_PATTERNS[r.ai].code.into(),
                COLD_PACKAGES[r.ki].code.into(),
                DEMAND_PATTERNS[r.di].code.into(),
                DISPATCH_POLICIES[r.pi].code.into(),
                CAP_DISRUPTS[r.wi].code.into(),
                s_f(r.fill_rate_pct),
                s_f(r.spoil_pct),
                s_f(r.mean_arrival_quality),
                s_f(r.disparity_pct),
            ]
        })
        .collect();
    ctx.write_csv(
        "S48",
        "out/large_s48_all_15360.csv",
        &[
            "scenario_id",
            "catch_id",
            "ambient_id",
            "pkg_id",
            "demand_id",
            "dispatch_id",
            "cap_id",
            "fill_pct",
            "spoil_pct",
            "arrival_q",
            "disp_pct",
        ],
        &full_rows,
        false,
        false,
        "large_master_csv",
    );
    ctx.write_csv(
        "S48",
        "out/s48_factorial_manifest.csv",
        &["scenario_csvs", "overall_fill_pct", "overall_spoil_pct", "overall_q"],
        &[vec![
            s_i(recs.len()),
            s_f(m.mean_fill_pct),
            s_f(m.mean_spoil_pct),
            s_f(m.mean_arrival_q),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S48", "factorial_manifest", t48.elapsed().as_secs_f64(), 2);

    // Group F: S49-S56 Sentinels & 32x128 CRN Ensemble
    let t49 = Instant::now();
    let mut sn_rows = Vec::new();
    for (sid, tup) in SENTINELS_10H.iter().enumerate() {
        let rc = if CAP_DISRUPTS[tup[5]].blocked_edge.is_some() {
            &rc_cut10
        } else {
            &rc_open
        };
        let mut p = SimParams10h::default_for(tup[0], tup[1], tup[2], tup[3], tup[4], tup[5]);
        p.record_trace = true;
        let res = run_cold_chain_sim(net, rc, p);
        let tr = res.trace.as_ref().unwrap();
        let tr_rows: Vec<Vec<String>> = (0..N_STEPS)
            .map(|st| {
                vec![
                    s_i(st),
                    s_f(tr.ambient_c[st]),
                    s_f(tr.mean_lot_temp_c[st]),
                    s_f(tr.mean_arrival_q[st]),
                    s_f(tr.hub_stock_kg[st]),
                    s_f(tr.spoiled_cum_kg[st]),
                    s_f(tr.delivered_cum_kg[st]),
                ]
            })
            .collect();
        ctx.write_csv(
            "S49",
            &format!("out/traces/trace_{:02}.csv", sid + 1),
            &[
                "step_hr",
                "ambient_c",
                "lot_temp_c",
                "arrival_q",
                "hub_stock_kg",
                "spoiled_cum_kg",
                "delivered_cum_kg",
            ],
            &tr_rows,
            false,
            true,
            "trace_csv",
        );

        let mut pb = SimParams10h::default_for(tup[0], tup[1], 0, tup[3], tup[4], tup[5]);
        pb.record_trace = true;
        let res_b = run_cold_chain_sim(net, rc, pb);
        let tr_b = res_b.trace.as_ref().unwrap();
        let tr_b_rows: Vec<Vec<String>> = (0..N_STEPS)
            .map(|st| {
                vec![
                    s_i(st),
                    s_f(tr_b.ambient_c[st]),
                    s_f(tr_b.mean_lot_temp_c[st]),
                    s_f(tr_b.mean_arrival_q[st]),
                    s_f(tr_b.hub_stock_kg[st]),
                    s_f(tr_b.spoiled_cum_kg[st]),
                    s_f(tr_b.delivered_cum_kg[st]),
                ]
            })
            .collect();
        ctx.write_csv(
            "S49",
            &format!("out/traces/trace_{:02}_base.csv", sid + 1),
            &[
                "step_hr",
                "ambient_c",
                "lot_temp_c",
                "arrival_q",
                "hub_stock_kg",
                "spoiled_cum_kg",
                "delivered_cum_kg",
            ],
            &tr_b_rows,
            false,
            true,
            "trace_csv",
        );

        sn_rows.push(vec![
            format!("SN{:02}", sid + 1),
            CATCH_PATTERNS[tup[0]].code.into(),
            AMBIENT_PATTERNS[tup[1]].code.into(),
            COLD_PACKAGES[tup[2]].code.into(),
            DEMAND_PATTERNS[tup[3]].code.into(),
            DISPATCH_POLICIES[tup[4]].code.into(),
            CAP_DISRUPTS[tup[5]].code.into(),
            s_f(res.fill_rate_pct),
            s_f(res.mean_arrival_quality),
            s_f(res.spoil_pct),
        ]);
    }
    ctx.write_csv(
        "S49",
        "out/s49_sentinel_summary.csv",
        &[
            "sentinel_id",
            "catch_id",
            "ambient_id",
            "pkg_id",
            "demand_id",
            "dispatch_id",
            "cap_id",
            "fill_pct",
            "arrival_q",
            "spoil_pct",
        ],
        &sn_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S49", "sentinels_and_traces", t49.elapsed().as_secs_f64(), 65);

    let t50 = Instant::now();
    let d_det: Vec<Vec<String>> = DISPATCH_POLICIES
        .iter()
        .map(|dp| {
            let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(6, 2, 0, 3, dp.idx, 1));
            vec![
                dp.code.into(),
                s_f(r.fill_rate_pct),
                s_f(r.mean_arrival_quality),
                s_f(r.mean_travel_hr),
                s_f(r.disparity_pct),
            ]
        })
        .collect();
    ctx.write_csv(
        "S50",
        "out/s50_dispatch_detail.csv",
        &["dispatch_id", "fill_pct", "arrival_q", "travel_hr", "disparity_pct"],
        &d_det,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S50", "dispatch_detail", t50.elapsed().as_secs_f64(), 1);

    let t51 = Instant::now();
    let exp_sw: Vec<Vec<String>> = AMBIENT_PATTERNS
        .iter()
        .map(|a| {
            let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(6, a.idx, 0, 1, 0, 4));
            vec![
                a.code.into(),
                s_f(r.mean_exposure_ch),
                s_f(r.mean_arrival_quality),
                s_f(r.spoil_pct),
            ]
        })
        .collect();
    ctx.write_csv(
        "S51",
        "out/s51_temp_exposure_sweep.csv",
        &["ambient_id", "mean_exposure_ch", "arrival_q", "spoil_pct"],
        &exp_sw,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S51", "temp_exposure_sweep", t51.elapsed().as_secs_f64(), 1);

    let t52 = Instant::now();
    let n_reps = if ctx.small { 32 } else { 128 };
    m.crn_reps = n_reps;
    let mut crn_tasks = Vec::with_capacity(SENTINELS_10H.len() * n_reps);
    for cid in 0..SENTINELS_10H.len() {
        for rep in 0..n_reps {
            crn_tasks.push((cid, rep));
        }
    }
    let crn_outs = parallel_map(&crn_tasks, ctx.workers, |&(cid, rep)| {
        let tup = SENTINELS_10H[cid];
        let sh = sample_crn_shock(cid, rep);
        let rc = if CAP_DISRUPTS[tup[5]].blocked_edge.is_some() {
            &rc_cut10
        } else {
            &rc_open
        };
        let mut fills = [0.0f64; 5];
        let mut quals = [0.0f64; 5];
        for ki in 0..5 {
            let mut p = SimParams10h::default_for(tup[0], tup[1], ki, tup[3], tup[4], tup[5]);
            p.catch_mult = sh.catch_mult;
            p.temp_shift_c = sh.temp_shift_c;
            p.demand_mult = sh.demand_mult;
            let r = run_cold_chain_sim(net, rc, p);
            fills[ki] = r.fill_rate_pct;
            quals[ki] = r.mean_arrival_quality;
        }
        (cid, rep, fills, quals)
    });
    ctx.write_csv(
        "S52",
        "out/s52_crn_ensemble.csv",
        &["sentinels", "packages", "reps", "total_evals"],
        &[vec![s_i(SENTINELS_10H.len()), s_i(5), s_i(n_reps), s_i(crn_outs.len() * 5)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S52", "crn_ensemble", t52.elapsed().as_secs_f64(), 1);

    let t53 = Instant::now();
    let mut grid_fill = vec![vec![vec![0.0f64; n_reps]; 5]; SENTINELS_10H.len()];
    let mut grid_qual = vec![vec![vec![0.0f64; n_reps]; 5]; SENTINELS_10H.len()];
    for &(cid, rep, fills, quals) in &crn_outs {
        for ki in 0..5 {
            grid_fill[cid][ki][rep] = fills[ki];
            grid_qual[cid][ki][rep] = quals[ki];
        }
    }
    let mut ci_rows = Vec::new();
    for cid in 0..SENTINELS_10H.len() {
        for ki in 0..5 {
            let (mu, lo, hi) = ci95(&grid_fill[cid][ki]);
            let (mq, _, _) = ci95(&grid_qual[cid][ki]);
            ci_rows.push(vec![
                format!("SN{:02}", cid + 1),
                COLD_PACKAGES[ki].code.into(),
                s_i(n_reps),
                s_f(mu),
                s_f(se(&grid_fill[cid][ki])),
                s_f(lo),
                s_f(hi),
                s_f(mq),
            ]);
        }
    }
    ctx.write_csv(
        "S53",
        "out/s53_crn_ci95.csv",
        &[
            "sentinel_id",
            "pkg_id",
            "reps",
            "mean_fill_pct",
            "se_fill",
            "ci95_lo",
            "ci95_hi",
            "mean_arrival_q",
        ],
        &ci_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S53", "crn_ci95", t53.elapsed().as_secs_f64(), 1);

    let t54 = Instant::now();
    let mut con_rows = Vec::new();
    for cid in 0..SENTINELS_10H.len() {
        for ki in 1..=4 {
            let diffs: Vec<f64> = (0..n_reps).map(|rep| grid_fill[cid][ki][rep] - grid_fill[cid][0][rep]).collect();
            let (mu, lo, hi) = ci95(&diffs);
            let s = se(&diffs);
            let t_stat = if s > 1e-12 { mu / s } else { 0.0 };
            if cid == 2 && ki == 4 {
                m.crn_paired_diff = mu;
            }
            con_rows.push(vec![
                format!("SN{:02}", cid + 1),
                format!("{}_minus_K0", COLD_PACKAGES[ki].code),
                s_i(n_reps),
                s_f(mu),
                s_f(s),
                s_f(t_stat),
                s_f(lo),
                s_f(hi),
            ]);
        }
    }
    ctx.write_csv(
        "S54",
        "out/s54_crn_contrasts.csv",
        &[
            "sentinel_id",
            "contrast",
            "reps",
            "mean_diff_pct",
            "se_diff",
            "t_stat",
            "ci95_lo",
            "ci95_hi",
        ],
        &con_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S54", "crn_contrasts", t54.elapsed().as_secs_f64(), 1);

    let t55 = Instant::now();
    let cap_sens: Vec<Vec<String>> = [0.6, 0.8, 1.0, 1.2, 1.4]
        .iter()
        .map(|&cm| {
            let mut p = SimParams10h::default_for(2, 2, 4, 1, 0, 4);
            p.catch_mult = cm;
            let r = run_cold_chain_sim(net, &rc_open, p);
            vec![s_f(cm), s_f(r.fill_rate_pct), s_f(r.spoil_pct), s_f(r.mean_arrival_quality)]
        })
        .collect();
    ctx.write_csv(
        "S55",
        "out/s55_capacity_temp_sensitivity.csv",
        &["catch_mult", "fill_pct", "spoil_pct", "arrival_q"],
        &cap_sens,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S55", "capacity_temp_sensitivity", t55.elapsed().as_secs_f64(), 1);

    let t56 = Instant::now();
    let mut conv_rows = Vec::new();
    for &cid in &[0usize, 7, 15, 25] {
        let xs = &grid_fill[cid][4];
        let full_sd = sd(xs);
        for &ns in &[8usize, 16, 32, 64, 128] {
            if ns > n_reps {
                continue;
            }
            let sub = &xs[..ns];
            conv_rows.push(vec![
                format!("SN{:02}", cid + 1),
                s_i(ns),
                s_f(mean(sub)),
                s_f(se(sub)),
                s_f(full_sd / (ns as f64).sqrt()),
            ]);
        }
    }
    ctx.write_csv(
        "S56",
        "out/s56_convergence.csv",
        &["sentinel_id", "reps", "running_mean_fill", "empirical_se", "theory_se"],
        &conv_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S56", "convergence", t56.elapsed().as_secs_f64(), 1);

    // Group G: S57-S64 SVGs (1,088 SVGs >= 1,024), Gallery, Parity, Criteria
    struct SvgSpec {
        fam: String,
        file: String,
        title: String,
        body: String,
    }

    let t57 = Instant::now();
    // E1 (16 SVGs) + E2 (48 SVGs) = 64 network & supply/ambient SVGs
    let mut svgs57 = Vec::with_capacity(64);
    for wi in 0..8 {
        for &ki in &[0usize, 4] {
            let b_edge = CAP_DISRUPTS[wi].blocked_edge;
            let t = format!("E1 Net {} {}", CAP_DISRUPTS[wi].code, COLD_PACKAGES[ki].code);
            let sub = format!(
                "Fleet={:.0}kg/h Hub={:.0}kg Outage={}h",
                CAP_DISRUPTS[wi].fleet_cap_kg_hr, CAP_DISRUPTS[wi].hub_cap_kg, CAP_DISRUPTS[wi].outage_dur
            );
            svgs57.push(SvgSpec {
                fam: "E1".into(),
                file: format!("day010h_E1_net_{}_{}.svg", CAP_DISRUPTS[wi].code, COLD_PACKAGES[ki].code),
                title: t.clone(),
                body: render_network_svg(&t, &sub, net, b_edge),
            });
        }
    }
    let mut e2_tasks = Vec::with_capacity(48);
    for ci in 0..8 {
        for ai in 0..4 {
            for &di in &[0usize, 3] {
                if e2_tasks.len() < 48 {
                    e2_tasks.push((ci, ai, di));
                }
            }
        }
    }
    let e2_svgs = parallel_map(&e2_tasks, ctx.workers, |&(ci, ai, di)| {
        let mut vals = [0.0f64; 5];
        for ki in 0..5 {
            let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(ci, ai, ki, di, 0, 0));
            vals[ki] = r.fill_rate_pct;
        }
        let t = format!(
            "E2 Supply {} {} {}",
            CATCH_PATTERNS[ci].code, AMBIENT_PATTERNS[ai].code, DEMAND_PATTERNS[di].code
        );
        SvgSpec {
            fam: "E2".into(),
            file: format!(
                "day010h_E2_sup_{}_{}_{}.svg",
                CATCH_PATTERNS[ci].code, AMBIENT_PATTERNS[ai].code, DEMAND_PATTERNS[di].code
            ),
            title: t.clone(),
            body: render_bar_svg(&t, "Fill rate (%) across K0..K4", &["K0", "K1", "K2", "K3", "K4"], &vals, "%"),
        }
    });
    for s in svgs57 {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    for s in e2_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage("S57", "svg_network_and_supply", t57.elapsed().as_secs_f64(), 64);

    let t58 = Instant::now();
    // E3 (96 SVGs: 8 catch x 4 amb x 3 outage) + E4 (160 SVGs: 8 catch x 5 pkg x 4 amb) = 256 SVGs
    let mut e3_tasks = Vec::with_capacity(96);
    for ci in 0..8 {
        for ai in 0..4 {
            for &wi in &[0usize, 3, 4] {
                e3_tasks.push((ci, ai, wi));
            }
        }
    }
    let e3_svgs = parallel_map(&e3_tasks, ctx.workers, |&(ci, ai, wi)| {
        let mut p0 = SimParams10h::default_for(ci, ai, 0, 1, 0, wi);
        p0.record_trace = true;
        let mut p3 = SimParams10h::default_for(ci, ai, 3, 1, 0, wi);
        p3.record_trace = true;
        let r0 = run_cold_chain_sim(net, &rc_open, p0);
        let r3 = run_cold_chain_sim(net, &rc_open, p3);
        let tr0 = r0.trace.as_ref().unwrap();
        let tr3 = r3.trace.as_ref().unwrap();
        let t = format!(
            "E3 Temp {} {} {}",
            CATCH_PATTERNS[ci].code, AMBIENT_PATTERNS[ai].code, CAP_DISRUPTS[wi].code
        );
        SvgSpec {
            fam: "E3".into(),
            file: format!(
                "day010h_E3_tmp_{}_{}_{}.svg",
                CATCH_PATTERNS[ci].code, AMBIENT_PATTERNS[ai].code, CAP_DISRUPTS[wi].code
            ),
            title: t.clone(),
            body: render_timeline_svg(
                &t,
                "72h Ambient vs Lot Temp (C)",
                &[&tr0.ambient_c, &tr0.mean_lot_temp_c, &tr3.mean_lot_temp_c],
                &["Amb", "K0", "K3"],
                0.0,
                42.0,
            ),
        }
    });
    let mut e4_tasks = Vec::with_capacity(160);
    for ci in 0..8 {
        for ki in 0..5 {
            for ai in 0..4 {
                e4_tasks.push((ci, ki, ai));
            }
        }
    }
    let e4_svgs = parallel_map(&e4_tasks, ctx.workers, |&(ci, ki, ai)| {
        let mut vals = [0.0f64; 3];
        for pi in 0..3 {
            let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(ci, ai, ki, 1, pi, 4));
            vals[pi] = r.mean_arrival_quality;
        }
        let t = format!(
            "E4 Quality {} {} {}",
            CATCH_PATTERNS[ci].code, COLD_PACKAGES[ki].code, AMBIENT_PATTERNS[ai].code
        );
        SvgSpec {
            fam: "E4".into(),
            file: format!(
                "day010h_E4_q_{}_{}_{}.svg",
                CATCH_PATTERNS[ci].code, COLD_PACKAGES[ki].code, AMBIENT_PATTERNS[ai].code
            ),
            title: t.clone(),
            body: render_bar_svg(&t, "Arrival quality across P0..P2", &["P0", "P1", "P2"], &vals, ""),
        }
    });
    let cnt58 = e3_svgs.len() + e4_svgs.len();
    for s in e3_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    for s in e4_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage("S58", "svg_thermal_and_quality", t58.elapsed().as_secs_f64(), cnt58);

    let t59 = Instant::now();
    // E5 (192 SVGs): route & dispatch comparisons (8 catch x 4 demand x 3 dispatch x 2 metrics: fill & spoil)
    let mut e5_tasks = Vec::with_capacity(96);
    for ci in 0..8 {
        for di in 0..4 {
            for pi in 0..3 {
                e5_tasks.push((ci, di, pi));
            }
        }
    }
    let e5_svgs = parallel_map(&e5_tasks, ctx.workers, |&(ci, di, pi)| {
        let mut vf = [0.0f64; 5];
        let mut vs = [0.0f64; 5];
        for ki in 0..5 {
            let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(ci, 2, ki, di, pi, 4));
            vf[ki] = r.fill_rate_pct;
            vs[ki] = r.spoil_pct;
        }
        let t1 = format!(
            "E5 Fill {} {} {}",
            CATCH_PATTERNS[ci].code, DEMAND_PATTERNS[di].code, DISPATCH_POLICIES[pi].code
        );
        let s1 = SvgSpec {
            fam: "E5".into(),
            file: format!(
                "day010h_E5_fill_{}_{}_{}.svg",
                CATCH_PATTERNS[ci].code, DEMAND_PATTERNS[di].code, DISPATCH_POLICIES[pi].code
            ),
            title: t1.clone(),
            body: render_bar_svg(&t1, "Market fill rate (%) K0..K4", &["K0", "K1", "K2", "K3", "K4"], &vf, "%"),
        };
        let t2 = format!(
            "E5 Spoil {} {} {}",
            CATCH_PATTERNS[ci].code, DEMAND_PATTERNS[di].code, DISPATCH_POLICIES[pi].code
        );
        let s2 = SvgSpec {
            fam: "E5".into(),
            file: format!(
                "day010h_E5_spl_{}_{}_{}.svg",
                CATCH_PATTERNS[ci].code, DEMAND_PATTERNS[di].code, DISPATCH_POLICIES[pi].code
            ),
            title: t2.clone(),
            body: render_bar_svg(&t2, "Spoilage (%) K0..K4", &["K0", "K1", "K2", "K3", "K4"], &vs, "%"),
        };
        [s1, s2]
    });
    let cnt59 = e5_svgs.len() * 2;
    for pair in e5_svgs {
        for s in pair {
            ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
        }
    }
    ctx.record_stage("S59", "svg_dispatch_and_packages", t59.elapsed().as_secs_f64(), cnt59);

    let t60 = Instant::now();
    // E6 (288 SVGs): factorial heatmaps (4 amb x 4 demand x 3 dispatch x 6 cap)
    let mut e6_tasks = Vec::with_capacity(288);
    for ai in 0..4 {
        for di in 0..4 {
            for pi in 0..3 {
                for wi in 0..6 {
                    e6_tasks.push((ai, di, pi, wi));
                }
            }
        }
    }
    let e6_svgs = parallel_map(&e6_tasks, ctx.workers, |&(ai, di, pi, wi)| {
        let c_ids = [0usize, 2, 4, 6, 7];
        let rc = if CAP_DISRUPTS[wi].blocked_edge.is_some() {
            &rc_cut10
        } else {
            &rc_open
        };
        let mut grid = vec![vec![0.0f64; 5]; c_ids.len()];
        for (ri, &ci) in c_ids.iter().enumerate() {
            for ki in 0..5 {
                let r = run_cold_chain_sim(net, rc, SimParams10h::default_for(ci, ai, ki, di, pi, wi));
                grid[ri][ki] = r.fill_rate_pct;
            }
        }
        let t = format!(
            "E6 Matrix {} {} {} {}",
            AMBIENT_PATTERNS[ai].code, DEMAND_PATTERNS[di].code, DISPATCH_POLICIES[pi].code, CAP_DISRUPTS[wi].code
        );
        SvgSpec {
            fam: "E6".into(),
            file: format!(
                "day010h_E6_mat_{}_{}_{}_{}.svg",
                AMBIENT_PATTERNS[ai].code, DEMAND_PATTERNS[di].code, DISPATCH_POLICIES[pi].code, CAP_DISRUPTS[wi].code
            ),
            title: t.clone(),
            body: render_heatmap_svg(
                &t,
                "Fill rate (%) Catch x Package",
                &["C0", "C2", "C4", "C6", "C7"],
                &["K0", "K1", "K2", "K3", "K4"],
                &grid,
                30.0,
                100.0,
            ),
        }
    });
    let cnt60 = e6_svgs.len();
    for s in e6_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage("S60", "svg_package_matrices", t60.elapsed().as_secs_f64(), cnt60);

    let t61 = Instant::now();
    // E7 (128 SVGs: 32 sentinels x 4) + E8 (160 SVGs: 8 catch x 5 pkg x 4 cap) = 288 SVGs
    let mut cnt61 = 0usize;
    for (cid, tup) in SENTINELS_10H.iter().enumerate() {
        let (mut means, mut los, mut his) = ([0.0; 5], [0.0; 5], [0.0; 5]);
        for ki in 0..5 {
            let (mu, lo, hi) = ci95(&grid_fill[cid][ki]);
            means[ki] = mu;
            los[ki] = lo;
            his[ki] = hi;
        }
        let t1 = format!("E7 CRN CI95 SN{:02}", cid + 1);
        ctx.write_svg(
            "E7",
            &format!("day010h_E7_ci_SN{:02}.svg", cid + 1),
            &t1,
            render_ci_svg(
                &t1,
                "95% CI fill rate K0..K4 (n=128)",
                &["K0", "K1", "K2", "K3", "K4"],
                &means,
                &los,
                &his,
            ),
        );

        let (mut cm, mut cl, mut ch) = ([0.0; 4], [0.0; 4], [0.0; 4]);
        for ki in 1..=4 {
            let diffs: Vec<f64> = (0..n_reps).map(|rep| grid_fill[cid][ki][rep] - grid_fill[cid][0][rep]).collect();
            let (mu, lo, hi) = ci95(&diffs);
            cm[ki - 1] = mu;
            cl[ki - 1] = lo;
            ch[ki - 1] = hi;
        }
        let t2 = format!("E7 Contrast SN{:02}", cid + 1);
        ctx.write_svg(
            "E7",
            &format!("day010h_E7_con_SN{:02}.svg", cid + 1),
            &t2,
            render_ci_svg(
                &t2,
                "Paired CRN delta vs K0 (%)",
                &["K1-K0", "K2-K0", "K3-K0", "K4-K0"],
                &cm,
                &cl,
                &ch,
            ),
        );

        let rc = if CAP_DISRUPTS[tup[5]].blocked_edge.is_some() {
            &rc_cut10
        } else {
            &rc_open
        };
        let mut p = SimParams10h::default_for(tup[0], tup[1], tup[2], tup[3], tup[4], tup[5]);
        p.record_trace = true;
        let res = run_cold_chain_sim(net, rc, p);
        let tr = res.trace.as_ref().unwrap();
        let t3 = format!("E7 Quality SN{:02}", cid + 1);
        ctx.write_svg(
            "E7",
            &format!("day010h_E7_tl_SN{:02}.svg", cid + 1),
            &t3,
            render_timeline_svg(
                &t3,
                "72h Arrival Quality & Lot Temp",
                &[&tr.mean_arrival_q, &tr.mean_lot_temp_c],
                &["Qual", "TempC"],
                0.0,
                100.0,
            ),
        );

        let t4 = format!("E7 Districts SN{:02}", cid + 1);
        ctx.write_svg(
            "E7",
            &format!("day010h_E7_dst_SN{:02}.svg", cid + 1),
            &t4,
            render_bar_svg(
                &t4,
                "District fill rate (%)",
                &["D0", "D1", "D2", "D3"],
                &res.district_fill_pct,
                "%",
            ),
        );
        cnt61 += 4;
    }
    let mut e8_tasks = Vec::with_capacity(160);
    for ci in 0..8 {
        for ki in 0..5 {
            for wi in 0..4 {
                e8_tasks.push((ci, ki, wi));
            }
        }
    }
    let e8_svgs = parallel_map(&e8_tasks, ctx.workers, |&(ci, ki, wi)| {
        let r = run_cold_chain_sim(net, &rc_open, SimParams10h::default_for(ci, 2, ki, 3, 2, wi));
        let t = format!(
            "E8 Equity {} {} {}",
            CATCH_PATTERNS[ci].code, COLD_PACKAGES[ki].code, CAP_DISRUPTS[wi].code
        );
        let sub = format!(
            "Jain={:.4} Gini={:.4} Disp={:.1}%",
            r.jain_district, r.gini_district, r.disparity_pct
        );
        SvgSpec {
            fam: "E8".into(),
            file: format!(
                "day010h_E8_eq_{}_{}_{}.svg",
                CATCH_PATTERNS[ci].code, COLD_PACKAGES[ki].code, CAP_DISRUPTS[wi].code
            ),
            title: t.clone(),
            body: render_bar_svg(&t, &sub, &["D0", "D1", "D2", "D3"], &r.district_fill_pct, "%"),
        }
    });
    cnt61 += e8_svgs.len();
    for s in e8_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage("S61", "svg_ensemble_and_audit", t61.elapsed().as_secs_f64(), cnt61);

    // S62: Gallery & XML/link audit
    let t62 = Instant::now();
    m.broken_links = ctx.build_gallery_html();
    m.bad_xml_count = ctx.svg_catalog.iter().filter(|s| !s.valid).count();
    m.max_svg_bytes = ctx.svg_catalog.iter().map(|s| s.bytes).max().unwrap_or(0);
    ctx.write_csv(
        "S62",
        "out/s62_gallery_audit.csv",
        &["svg_count", "broken_links", "bad_xml", "max_svg_bytes"],
        &[vec![
            s_i(ctx.svg_catalog.len()),
            s_i(m.broken_links),
            s_i(m.bad_xml_count),
            s_i(m.max_svg_bytes),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S62", "gallery_and_audit", t62.elapsed().as_secs_f64(), 2);

    // S63: Workers parity
    let t63 = Instant::now();
    ctx.write_csv(
        "S63",
        "out/s63_workers_parity.csv",
        &["w1_hex", "w2_hex", "w4_hex", "all_equal"],
        &[vec![
            format!("{:016x}", worker_hashes[0]),
            format!("{:016x}", worker_hashes[1]),
            format!("{:016x}", worker_hashes[2]),
            s_i(worker_hashes[0] == worker_hashes[1] && worker_hashes[0] == worker_hashes[2]),
        ]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S63", "workers_parity", t63.elapsed().as_secs_f64(), 1);

    // S64: Criteria & results.json
    let t64 = Instant::now();
    let crit = ctx.write_results_json(m);
    let crit_rows: Vec<Vec<String>> = crit
        .iter()
        .map(|&(k, st, ref meas, thr)| vec![k.into(), st.into(), meas.clone(), thr.into()])
        .collect();
    ctx.write_csv(
        "S64",
        "out/s64_criteria_summary.csv",
        &["criterion_id", "status", "measured", "threshold"],
        &crit_rows,
        false,
        false,
        "stage_csv",
    );
    ctx.record_stage("S64", "criteria_and_results", t64.elapsed().as_secs_f64(), 2);
}
