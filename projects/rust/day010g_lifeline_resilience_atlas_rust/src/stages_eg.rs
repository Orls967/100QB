//! Stages S39-S64 (Groups E-G): 15,360 Grid, 32x128 CRN Ensemble, 1,088 SVGs, and Audit.

use std::time::Instant;

use crate::audit::{audit_layers, evaluate_district_retrofit_gains, rank_scenarios_by_loss, summarize_dep_crew_matrix};
use crate::city::CityLifeline;
use crate::config::{CREW_POLICIES, DEP_CONFIGS, EQUAL_BUDGET_CAP, N_DISTRICTS, N_STEPS, QUAKES, RESPONSE_CAPS, RETROFITS, SOILS};
use crate::hazard::{precompute_fragility, sample_damage, sample_damage_from_table};
use crate::io::{RunContext, SharedMetrics10g};
use crate::recovery::simulate_recovery;
use crate::rng::{derive_seed, parallel_map};
use crate::scenario::{build_factorial_jobs, run_factorial, write_scenario_batch, ScenarioRecord};
use crate::stats::{ci95, gini_coeff, jain_equity, mean, median_iqr, sd, se};
use crate::svg::{render_bar_svg, render_ci_svg, render_city_hazard_svg, render_heatmap_svg, render_timeline_svg};

// 32 deterministic sentinel configurations: (qi, gi, ri, di, ci, pi)
pub const SENTINELS_10G: [[usize; 6]; 32] = [
    [0, 0, 0, 0, 0, 1],
    [1, 1, 0, 0, 0, 2],
    [2, 2, 0, 0, 1, 3],
    [3, 2, 0, 0, 2, 4],
    [4, 3, 0, 0, 0, 2],
    [5, 1, 0, 1, 1, 3],
    [6, 2, 0, 0, 2, 5],
    [7, 3, 0, 0, 1, 1],
    [1, 1, 1, 0, 0, 2],
    [2, 2, 1, 0, 1, 3],
    [4, 3, 1, 0, 2, 4],
    [6, 2, 1, 0, 2, 5],
    [7, 3, 1, 1, 1, 2],
    [2, 2, 2, 0, 0, 3],
    [4, 3, 2, 0, 1, 4],
    [6, 2, 2, 0, 2, 5],
    [7, 3, 2, 0, 1, 2],
    [1, 1, 3, 0, 2, 3],
    [3, 2, 3, 0, 1, 4],
    [6, 2, 3, 0, 2, 5],
    [7, 3, 3, 0, 0, 1],
    [2, 2, 4, 0, 2, 3],
    [3, 2, 4, 0, 1, 4],
    [4, 3, 4, 0, 2, 5],
    [5, 1, 4, 2, 0, 6],
    [6, 2, 4, 0, 2, 5],
    [7, 3, 4, 0, 2, 7],
    [6, 3, 0, 2, 1, 3],
    [6, 3, 4, 2, 2, 5],
    [7, 2, 0, 3, 0, 0],
    [7, 2, 4, 3, 2, 6],
    [4, 2, 4, 1, 2, 7],
];

fn s_f(v: f64) -> String {
    format!("{v:.6}")
}
fn s_i<T: std::fmt::Display>(v: T) -> String {
    format!("{v}")
}

fn aggregate_row(g_type: &str, g_val: &str, sub: &[&ScenarioRecord]) -> Vec<String> {
    let n = sub.len();
    let loss: Vec<f64> = sub.iter().map(|r| r.weighted_loss_hr).collect();
    let t90: Vec<f64> = sub.iter().map(|r| r.t90_hr).collect();
    let t100: Vec<f64> = sub.iter().map(|r| r.t100_hr).collect();
    let r_fail: Vec<f64> = sub.iter().map(|r| r.road_fail_pct).collect();
    let p_fail: Vec<f64> = sub.iter().map(|r| r.power_fail_pct).collect();
    let w_fail: Vec<f64> = sub.iter().map(|r| r.water_fail_pct).collect();
    let disp: Vec<f64> = sub.iter().map(|r| r.disparity_hr).collect();
    let jn: Vec<f64> = sub.iter().map(|r| r.jain_district).collect();
    let (med_loss, iqr_loss) = median_iqr(&loss);
    vec![
        g_type.to_string(),
        g_val.to_string(),
        s_i(n),
        s_f(mean(&loss)),
        s_f(med_loss),
        s_f(iqr_loss),
        s_f(mean(&t90)),
        s_f(mean(&t100)),
        s_f(mean(&r_fail)),
        s_f(mean(&p_fail)),
        s_f(mean(&w_fail)),
        s_f(mean(&disp)),
        s_f(mean(&jn)),
    ]
}

pub fn run_groups_eg(ctx: &mut RunContext, city: &CityLifeline, m: &mut SharedMetrics10g, worker_hashes: [u64; 3], repeat_identical: bool) {
    m.worker_hashes = worker_hashes;
    m.repeat_identical = repeat_identical;

    // Group E: S39-S48 Retrofit & 15,360 Grid
    let t39 = Instant::now();
    let ret_rows: Vec<Vec<String>> = RETROFITS
        .iter()
        .map(|r| {
            vec![
                r.code.to_string(),
                r.name.to_string(),
                s_f(r.cost_units),
                s_f(r.fac_hardening),
                s_f(r.road_hardening),
                s_f(r.util_redundancy),
            ]
        })
        .collect();
    ctx.write_csv(
        "S39",
        "out/s39_retrofit_strategies.csv",
        &["retrofit_id", "name", "cost_units", "fac_hard", "road_hard", "util_red"],
        &ret_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S39", "retrofit_strategies", t39.elapsed().as_secs_f64(), 1);

    let t40 = Instant::now();
    let bud_rows: Vec<Vec<String>> = RETROFITS
        .iter()
        .map(|r| {
            vec![
                r.code.to_string(),
                s_f(r.cost_units),
                s_f(EQUAL_BUDGET_CAP),
                s_i(r.idx == 0 || (r.cost_units - EQUAL_BUDGET_CAP).abs() < 1e-9),
            ]
        })
        .collect();
    ctx.write_csv(
        "S40",
        "out/s40_budget_audit.csv",
        &["retrofit_id", "cost_units", "budget_cap", "within_parity"],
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
        &["total_jobs", "quakes", "soils", "retrofits", "deps", "crews", "resp"],
        &[vec![
            s_i(jobs.len()),
            s_i(QUAKES.len()),
            s_i(SOILS.len()),
            s_i(RETROFITS.len()),
            s_i(DEP_CONFIGS.len()),
            s_i(CREW_POLICIES.len()),
            s_i(RESPONSE_CAPS.len()),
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
    let recs = run_factorial(city, &jobs, ctx.workers);
    let el43 = t43.elapsed().as_secs_f64();
    m.total_scenarios = recs.len();
    m.mono_viol = recs.iter().map(|r| r.mono_viol).sum();
    let all_loss: Vec<f64> = recs.iter().map(|r| r.weighted_loss_hr).collect();
    let all_t90: Vec<f64> = recs.iter().map(|r| r.t90_hr).collect();
    m.mean_loss_hr = mean(&all_loss);
    m.mean_t90_hr = mean(&all_t90);
    ctx.write_csv(
        "S43",
        "out/s43_parallel_exec.csv",
        &["workers", "scenarios", "elapsed_sec", "mean_loss_hr", "mean_t90_hr", "mono_viol"],
        &[vec![
            s_i(ctx.workers),
            s_i(recs.len()),
            s_f(el43),
            s_f(m.mean_loss_hr),
            s_f(m.mean_t90_hr),
            s_i(m.mono_viol),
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
    let all_refs: Vec<&ScenarioRecord> = recs.iter().collect();
    let agg_cols = [
        "group_type",
        "group_value",
        "n_scenarios",
        "mean_loss_hr",
        "med_loss_hr",
        "iqr_loss_hr",
        "mean_t90_hr",
        "mean_t100_hr",
        "road_fail_pct",
        "power_fail_pct",
        "water_fail_pct",
        "mean_disp_hr",
        "mean_jain",
    ];
    let mut agg_rows = vec![aggregate_row("overall", "ALL", &all_refs)];
    for q in &QUAKES {
        let sub: Vec<&ScenarioRecord> = recs.iter().filter(|r| r.qi == q.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("quake", q.code, &sub));
        }
    }
    for g in &SOILS {
        let sub: Vec<&ScenarioRecord> = recs.iter().filter(|r| r.gi == g.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("soil", g.code, &sub));
        }
    }
    for r_sp in &RETROFITS {
        let sub: Vec<&ScenarioRecord> = recs.iter().filter(|r| r.ri == r_sp.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("retrofit", r_sp.code, &sub));
        }
    }
    for d in &DEP_CONFIGS {
        let sub: Vec<&ScenarioRecord> = recs.iter().filter(|r| r.di == d.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("dep", d.code, &sub));
        }
    }
    for c in &CREW_POLICIES {
        let sub: Vec<&ScenarioRecord> = recs.iter().filter(|r| r.ci == c.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("crew", c.code, &sub));
        }
    }
    for p in &RESPONSE_CAPS {
        let sub: Vec<&ScenarioRecord> = recs.iter().filter(|r| r.pi == p.idx).collect();
        if !sub.is_empty() {
            agg_rows.push(aggregate_row("resp", p.code, &sub));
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
    let mut ret_comp_rows = Vec::new();
    for q in &QUAKES {
        for r_sp in &RETROFITS {
            let sub: Vec<&ScenarioRecord> = recs.iter().filter(|r| r.qi == q.idx && r.ri == r_sp.idx).collect();
            if !sub.is_empty() {
                ret_comp_rows.push(aggregate_row(q.code, r_sp.code, &sub));
            }
        }
    }
    ctx.write_csv(
        "S46",
        "out/s46_retrofit_comparison.csv",
        &agg_cols,
        &ret_comp_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S46", "retrofit_comparison", t46.elapsed().as_secs_f64(), 1);

    let t47 = Instant::now();
    let mut eq_rows = Vec::new();
    for r_sp in &RETROFITS {
        for c in &CREW_POLICIES {
            let sub: Vec<&ScenarioRecord> = recs.iter().filter(|r| r.ri == r_sp.idx && r.ci == c.idx).collect();
            if sub.is_empty() {
                continue;
            }
            let mut d_loss = [0.0f64; N_DISTRICTS];
            for r in &sub {
                for d in 0..N_DISTRICTS {
                    d_loss[d] += r.district_loss_hr[d];
                }
            }
            for d in 0..N_DISTRICTS {
                d_loss[d] /= sub.len() as f64;
            }
            eq_rows.push(vec![
                r_sp.code.to_string(),
                c.code.to_string(),
                s_f(d_loss[0]),
                s_f(d_loss[1]),
                s_f(d_loss[2]),
                s_f(d_loss[3]),
                s_f(jain_equity(&d_loss)),
                s_f(gini_coeff(&d_loss)),
            ]);
        }
    }
    ctx.write_csv(
        "S47",
        "out/s47_district_equity.csv",
        &[
            "retrofit_id",
            "crew_id",
            "d0_loss_hr",
            "d1_loss_hr",
            "d2_loss_hr",
            "d3_loss_hr",
            "jain",
            "gini",
        ],
        &eq_rows,
        true,
        true,
        "stage_csv",
    );
    let dmg_all: Vec<_> = RETROFITS
        .iter()
        .map(|r| sample_damage(city, &QUAKES[6], &SOILS[2], r, 4747))
        .collect();
    let d_gains = evaluate_district_retrofit_gains(city, &dmg_all[0], &dmg_all);
    ctx.write_csv(
        "S47",
        "out/s47_district_retrofit_gains.csv",
        &["retrofit_id", "district_id", "loss_hr", "delta_vs_r0_hr", "t90_hr"],
        &d_gains,
        false,
        true,
        "stage_csv",
    );
    let dep_crew = summarize_dep_crew_matrix(&recs);
    ctx.write_csv(
        "S47",
        "out/s47_dep_crew_matrix.csv",
        &[
            "dep_id",
            "crew_id",
            "n_scenarios",
            "mean_loss_hr",
            "med_loss_hr",
            "iqr_loss_hr",
            "mean_t90_hr",
        ],
        &dep_crew,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S47", "district_equity", t47.elapsed().as_secs_f64(), 3);

    let t48 = Instant::now();
    let (best_sc, worst_sc) = rank_scenarios_by_loss(&recs, 5);
    let mut rank_rows = Vec::new();
    for r in best_sc {
        rank_rows.push(vec![
            "lowest".into(),
            format!("sc_{:05}", r.sc_num),
            QUAKES[r.qi].code.into(),
            RETROFITS[r.ri].code.into(),
            s_f(r.weighted_loss_hr),
            s_f(r.t90_hr),
        ]);
    }
    for r in worst_sc {
        rank_rows.push(vec![
            "highest".into(),
            format!("sc_{:05}", r.sc_num),
            QUAKES[r.qi].code.into(),
            RETROFITS[r.ri].code.into(),
            s_f(r.weighted_loss_hr),
            s_f(r.t90_hr),
        ]);
    }
    ctx.write_csv(
        "S48",
        "out/s48_scenario_ranking.csv",
        &["rank_group", "scenario_id", "quake_id", "retrofit_id", "loss_hr", "t90_hr"],
        &rank_rows,
        true,
        true,
        "stage_csv",
    );
    let layer_aud: Vec<Vec<String>> = audit_layers(city, &dmg_all[0])
        .into_iter()
        .map(|a| {
            vec![
                a.layer_name.into(),
                s_i(a.total_components),
                s_i(a.failed_components),
                s_f(a.fail_pct),
                s_f(a.mean_repair_steps),
            ]
        })
        .collect();
    ctx.write_csv(
        "S48",
        "out/s48_layer_audit.csv",
        &["layer", "total_comp", "failed_comp", "fail_pct", "mean_repair_steps"],
        &layer_aud,
        false,
        true,
        "stage_csv",
    );
    let full_rows: Vec<Vec<String>> = recs
        .iter()
        .map(|r| {
            vec![
                format!("sc_{:05}", r.sc_num),
                QUAKES[r.qi].code.to_string(),
                SOILS[r.gi].code.to_string(),
                RETROFITS[r.ri].code.to_string(),
                DEP_CONFIGS[r.di].code.to_string(),
                CREW_POLICIES[r.ci].code.to_string(),
                RESPONSE_CAPS[r.pi].code.to_string(),
                s_f(r.weighted_loss_hr),
                s_f(r.t90_hr),
                s_f(r.disparity_hr),
            ]
        })
        .collect();
    ctx.write_csv(
        "S48",
        "out/large_s48_all_15360.csv",
        &[
            "scenario_id",
            "quake_id",
            "soil_id",
            "retrofit_id",
            "dep_id",
            "crew_id",
            "resp_id",
            "loss_hr",
            "t90_hr",
            "disp_hr",
        ],
        &full_rows,
        false,
        false,
        "large_master_csv",
    );
    ctx.write_csv(
        "S48",
        "out/s48_factorial_manifest.csv",
        &["scenario_csvs", "overall_mean_loss_hr", "overall_mean_t90_hr"],
        &[vec![s_i(recs.len()), s_f(m.mean_loss_hr), s_f(m.mean_t90_hr)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S48", "factorial_manifest", t48.elapsed().as_secs_f64(), 2);

    // Group F: S49-S56 Crew Dispatch & 32x128 CRN Ensemble
    let t49 = Instant::now();
    let mut sn_rows = Vec::new();
    for (sid, tup) in SENTINELS_10G.iter().enumerate() {
        let seed = derive_seed(49, sid as u64);
        let dmg = sample_damage(city, &QUAKES[tup[0]], &SOILS[tup[1]], &RETROFITS[tup[2]], seed);
        let rec = simulate_recovery(city, &dmg, &DEP_CONFIGS[tup[3]], tup[4], &RESPONSE_CAPS[tup[5]], true);
        let tr = rec.trace.as_ref().unwrap();
        let tr_rows: Vec<Vec<String>> = (0..N_STEPS)
            .map(|st| {
                vec![
                    s_i(st),
                    s_f(tr.fac_active_pct[st]),
                    s_f(tr.road_access_pct[st]),
                    s_f(tr.power_avail_pct[st]),
                    s_f(tr.water_avail_pct[st]),
                    s_i(tr.repaired_cum[st]),
                ]
            })
            .collect();
        ctx.write_csv(
            "S49",
            &format!("out/traces/trace_{:02}.csv", sid + 1),
            &[
                "step",
                "fac_active_pct",
                "road_access_pct",
                "power_avail_pct",
                "water_avail_pct",
                "repaired_cum",
            ],
            &tr_rows,
            false,
            true,
            "trace_csv",
        );

        let dmg_b = sample_damage(city, &QUAKES[tup[0]], &SOILS[tup[1]], &RETROFITS[0], seed);
        let rec_b = simulate_recovery(city, &dmg_b, &DEP_CONFIGS[tup[3]], tup[4], &RESPONSE_CAPS[tup[5]], true);
        let tr_b = rec_b.trace.as_ref().unwrap();
        let tr_b_rows: Vec<Vec<String>> = (0..N_STEPS)
            .map(|st| {
                vec![
                    s_i(st),
                    s_f(tr_b.fac_active_pct[st]),
                    s_f(tr_b.road_access_pct[st]),
                    s_f(tr_b.power_avail_pct[st]),
                    s_f(tr_b.water_avail_pct[st]),
                    s_i(tr_b.repaired_cum[st]),
                ]
            })
            .collect();
        ctx.write_csv(
            "S49",
            &format!("out/traces/trace_{:02}_base.csv", sid + 1),
            &[
                "step",
                "fac_active_pct",
                "road_access_pct",
                "power_avail_pct",
                "water_avail_pct",
                "repaired_cum",
            ],
            &tr_b_rows,
            false,
            true,
            "trace_csv",
        );

        sn_rows.push(vec![
            format!("SN{:02}", sid + 1),
            QUAKES[tup[0]].code.to_string(),
            SOILS[tup[1]].code.to_string(),
            RETROFITS[tup[2]].code.to_string(),
            DEP_CONFIGS[tup[3]].code.to_string(),
            CREW_POLICIES[tup[4]].code.to_string(),
            RESPONSE_CAPS[tup[5]].code.to_string(),
            s_f(rec.weighted_loss_hr),
            s_f(rec.t90_hr),
            s_f(rec_b.weighted_loss_hr),
        ]);
    }
    ctx.write_csv(
        "S49",
        "out/s49_sentinel_summary.csv",
        &[
            "sentinel_id",
            "quake_id",
            "soil_id",
            "retrofit_id",
            "dep_id",
            "crew_id",
            "resp_id",
            "loss_hr",
            "t90_hr",
            "base_r0_loss_hr",
        ],
        &sn_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S49", "sentinels_and_traces", t49.elapsed().as_secs_f64(), 65);

    let t50 = Instant::now();
    let dmg_c0 = sample_damage(city, &QUAKES[6], &SOILS[2], &RETROFITS[0], 5050);
    let crew_rows: Vec<Vec<String>> = CREW_POLICIES
        .iter()
        .map(|c| {
            let r = simulate_recovery(city, &dmg_c0, &DEP_CONFIGS[0], c.idx, &RESPONSE_CAPS[3], false);
            vec![
                c.code.to_string(),
                c.name.to_string(),
                s_f(r.t50_hr),
                s_f(r.t90_hr),
                s_f(r.t100_hr),
                s_f(r.weighted_loss_hr),
            ]
        })
        .collect();
    ctx.write_csv(
        "S50",
        "out/s50_crew_dispatch_compare.csv",
        &["crew_id", "name", "t50_hr", "t90_hr", "t100_hr", "weighted_loss_hr"],
        &crew_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S50", "crew_dispatch_compare", t50.elapsed().as_secs_f64(), 1);

    let t51 = Instant::now();
    let trv_rows: Vec<Vec<String>> = (0..4)
        .map(|d_i| {
            let r = simulate_recovery(city, &dmg_c0, &DEP_CONFIGS[d_i], 2, &RESPONSE_CAPS[3], false);
            vec![
                DEP_CONFIGS[d_i].code.to_string(),
                s_f(r.init_road_access_pct),
                s_f(r.t50_hr),
                s_f(r.t90_hr),
                s_f(r.weighted_loss_hr),
            ]
        })
        .collect();
    ctx.write_csv(
        "S51",
        "out/s51_travel_and_reachability.csv",
        &["dep_id", "init_road_access_pct", "t50_hr", "t90_hr", "weighted_loss_hr"],
        &trv_rows,
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S51", "travel_and_reachability", t51.elapsed().as_secs_f64(), 1);

    let t52 = Instant::now();
    let ord_rows: Vec<Vec<String>> = RESPONSE_CAPS
        .iter()
        .map(|p| {
            let r = simulate_recovery(city, &dmg_c0, &DEP_CONFIGS[0], 2, p, false);
            vec![
                p.code.to_string(),
                s_i(p.n_crews),
                s_i(p.delay_steps),
                s_f(r.t50_hr),
                s_f(r.t90_hr),
                s_f(r.weighted_loss_hr),
            ]
        })
        .collect();
    ctx.write_csv(
        "S52",
        "out/s52_repair_order_timing.csv",
        &["resp_id", "n_crews", "delay_steps", "t50_hr", "t90_hr", "weighted_loss_hr"],
        &ord_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S52", "repair_order_timing", t52.elapsed().as_secs_f64(), 1);

    let t53 = Instant::now();
    let n_reps = if ctx.small { 32 } else { 128 };
    m.crn_reps = n_reps;
    // Precompute FragilityTable once per (sentinel, retrofit) -> 160 tables instead of 20,480
    let mut crn_tables = Vec::with_capacity(SENTINELS_10G.len() * 5);
    for tup in &SENTINELS_10G {
        for ri in 0..5 {
            crn_tables.push(precompute_fragility(city, &QUAKES[tup[0]], &SOILS[tup[1]], &RETROFITS[ri]));
        }
    }
    let mut crn_tasks = Vec::with_capacity(SENTINELS_10G.len() * n_reps);
    for cid in 0..SENTINELS_10G.len() {
        for rep in 0..n_reps {
            crn_tasks.push((cid, rep));
        }
    }
    let crn_outs = parallel_map(&crn_tasks, ctx.workers, |&(cid, rep)| {
        let tup = SENTINELS_10G[cid];
        let seed = derive_seed(53, (cid as u64) * 10000 + (rep as u64));
        let mut losses = [0.0f64; 5];
        for ri in 0..5 {
            let dmg = sample_damage_from_table(city, &crn_tables[cid * 5 + ri], seed);
            let rec = simulate_recovery(city, &dmg, &DEP_CONFIGS[tup[3]], tup[4], &RESPONSE_CAPS[tup[5]], false);
            losses[ri] = rec.weighted_loss_hr;
        }
        (cid, rep, losses)
    });
    ctx.write_csv(
        "S53",
        "out/s53_crn_ensemble.csv",
        &["sentinels", "retrofits", "reps", "total_evals"],
        &[vec![s_i(SENTINELS_10G.len()), s_i(5), s_i(n_reps), s_i(crn_outs.len() * 5)]],
        false,
        true,
        "stage_csv",
    );
    ctx.record_stage("S53", "crn_ensemble", t53.elapsed().as_secs_f64(), 1);

    let t54 = Instant::now();
    let mut grid_loss = vec![vec![vec![0.0f64; n_reps]; 5]; SENTINELS_10G.len()];
    for &(cid, rep, losses) in &crn_outs {
        for ri in 0..5 {
            grid_loss[cid][ri][rep] = losses[ri];
        }
    }
    let mut ci_rows = Vec::new();
    let mut con_rows = Vec::new();
    for cid in 0..SENTINELS_10G.len() {
        for ri in 0..5 {
            let (mu, lo, hi) = ci95(&grid_loss[cid][ri]);
            ci_rows.push(vec![
                format!("SN{:02}", cid + 1),
                RETROFITS[ri].code.to_string(),
                s_i(n_reps),
                s_f(mu),
                s_f(se(&grid_loss[cid][ri])),
                s_f(lo),
                s_f(hi),
            ]);
        }
        for ri in 1..=4 {
            let diffs: Vec<f64> = (0..n_reps).map(|rep| grid_loss[cid][ri][rep] - grid_loss[cid][0][rep]).collect();
            let (mu, lo, hi) = ci95(&diffs);
            let s = se(&diffs);
            let t_stat = if s > 1e-12 { mu / s } else { 0.0 };
            if cid == 0 && ri == 4 {
                m.crn_paired_diff = mu;
            }
            con_rows.push(vec![
                format!("SN{:02}", cid + 1),
                format!("{}_minus_R0", RETROFITS[ri].code),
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
        "out/s54_crn_ci95_contrasts.csv",
        &[
            "sentinel_id",
            "contrast",
            "reps",
            "mean_diff_hr",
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
    ctx.write_csv(
        "S54",
        "out/s54_crn_ci95_levels.csv",
        &["sentinel_id", "retrofit_id", "reps", "mean_loss_hr", "se_hr", "ci95_lo", "ci95_hi"],
        &ci_rows,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S54", "crn_ci95_contrasts", t54.elapsed().as_secs_f64(), 2);

    let t55 = Instant::now();
    let crew_sens: Vec<Vec<String>> = [1usize, 2, 3, 4, 5, 6]
        .iter()
        .map(|&nc| {
            let mut p = RESPONSE_CAPS[3];
            p.n_crews = nc;
            let r = simulate_recovery(city, &dmg_c0, &DEP_CONFIGS[0], 2, &p, false);
            vec![s_i(nc), s_f(r.t50_hr), s_f(r.t90_hr), s_f(r.t100_hr), s_f(r.weighted_loss_hr)]
        })
        .collect();
    ctx.write_csv(
        "S55",
        "out/s55_crew_count_sensitivity.csv",
        &["n_crews", "t50_hr", "t90_hr", "t100_hr", "weighted_loss_hr"],
        &crew_sens,
        true,
        true,
        "stage_csv",
    );
    ctx.record_stage("S55", "crew_count_sensitivity", t55.elapsed().as_secs_f64(), 1);

    let t56 = Instant::now();
    let mut conv_rows = Vec::new();
    for &cid in &[0usize, 7, 15, 25] {
        let xs = &grid_loss[cid][4];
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
        &["sentinel_id", "reps", "running_mean_hr", "empirical_se", "theory_se"],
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
    // E1 (16 SVGs) + E2 (48 SVGs) = 64 city & shaking/damage maps
    let mut tasks57 = Vec::with_capacity(64);
    for &qi in &[0usize, 2, 5, 7] {
        for gi in 0..4 {
            tasks57.push((true, qi, gi, 0usize));
        }
    }
    for &qi in &[1usize, 4, 6, 7] {
        for gi in 0..4 {
            for &ri in &[0usize, 2, 4] {
                tasks57.push((false, qi, gi, ri));
            }
        }
    }
    let svgs57 = parallel_map(&tasks57, ctx.workers, |&(is_e1, qi, gi, ri)| {
        let dmg = sample_damage(
            city,
            &QUAKES[qi],
            &SOILS[gi],
            &RETROFITS[ri],
            derive_seed(57, (qi * 10 + gi) as u64),
        );
        if is_e1 {
            let t = format!("E1 City {} {}", QUAKES[qi].code, SOILS[gi].code);
            let sub = format!(
                "MeanI={:.2}, RoadFail={:.1}%, FacFail={:.1}%",
                dmg.mean_intensity, dmg.road_fail_pct, dmg.fac_fail_pct
            );
            SvgSpec {
                fam: "E1".into(),
                file: format!("day010g_E1_city_{}_{}.svg", QUAKES[qi].code, SOILS[gi].code),
                title: t.clone(),
                body: render_city_hazard_svg(&t, &sub, city, &QUAKES[qi], &SOILS[gi], Some(&dmg)),
            }
        } else {
            let t = format!("E2 Damage {} {} {}", QUAKES[qi].code, SOILS[gi].code, RETROFITS[ri].code);
            let sub = format!(
                "Road={:.1}% Power={:.1}% Water={:.1}%",
                dmg.road_fail_pct, dmg.power_fail_pct, dmg.water_fail_pct
            );
            SvgSpec {
                fam: "E2".into(),
                file: format!("day010g_E2_dmg_{}_{}_{}.svg", QUAKES[qi].code, SOILS[gi].code, RETROFITS[ri].code),
                title: t.clone(),
                body: render_city_hazard_svg(&t, &sub, city, &QUAKES[qi], &SOILS[gi], Some(&dmg)),
            }
        }
    });
    let cnt57 = svgs57.len();
    for s in svgs57 {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage("S57", "svg_city_and_hazard", t57.elapsed().as_secs_f64(), cnt57);

    let t58 = Instant::now();
    // E3 (96 SVGs) + E4 (160 SVGs) = 256 layer/dependency SVGs
    let mut e3_tasks = Vec::with_capacity(96);
    for qi in 0..8 {
        for gi in 0..4 {
            for ci in 0..3 {
                e3_tasks.push((qi, gi, ci));
            }
        }
    }
    let e3_svgs = parallel_map(&e3_tasks, ctx.workers, |&(qi, gi, ci)| {
        let mut vals = [0.0f64; 4];
        let dmg = sample_damage(city, &QUAKES[qi], &SOILS[gi], &RETROFITS[0], derive_seed(58, (qi * 10 + gi) as u64));
        for di in 0..4 {
            let r = simulate_recovery(city, &dmg, &DEP_CONFIGS[di], ci, &RESPONSE_CAPS[3], false);
            vals[di] = r.weighted_loss_hr;
        }
        let t = format!("E3 Cascade {} {} {}", QUAKES[qi].code, SOILS[gi].code, CREW_POLICIES[ci].code);
        SvgSpec {
            fam: "E3".into(),
            file: format!(
                "day010g_E3_cas_{}_{}_{}.svg",
                QUAKES[qi].code, SOILS[gi].code, CREW_POLICIES[ci].code
            ),
            title: t.clone(),
            body: render_bar_svg(&t, "Weighted loss (hr) across D0..D3", &["D0", "D1", "D2", "D3"], &vals, "h"),
        }
    });
    let mut e4_tasks = Vec::with_capacity(160);
    for qi in 0..8 {
        for ri in 0..5 {
            for di in 0..4 {
                e4_tasks.push((qi, ri, di));
            }
        }
    }
    let e4_svgs = parallel_map(&e4_tasks, ctx.workers, |&(qi, ri, di)| {
        let dmg = sample_damage(city, &QUAKES[qi], &SOILS[2], &RETROFITS[ri], derive_seed(58, (qi * 10 + 2) as u64));
        let svc = crate::cascade::eval_services(city, &dmg.node_failed, &dmg.edge_failed, &DEP_CONFIGS[di]);
        let vals = [
            svc.road_access_pct,
            svc.power_avail_pct,
            svc.water_avail_pct,
            100.0 * (svc.active_fac_count as f64) / 12.0,
        ];
        let t = format!("E4 Layers {} {} {}", QUAKES[qi].code, RETROFITS[ri].code, DEP_CONFIGS[di].code);
        SvgSpec {
            fam: "E4".into(),
            file: format!(
                "day010g_E4_lay_{}_{}_{}.svg",
                QUAKES[qi].code, RETROFITS[ri].code, DEP_CONFIGS[di].code
            ),
            title: t.clone(),
            body: render_bar_svg(
                &t,
                "Post-quake service availability (%)",
                &["Road", "Power", "Water", "Fac"],
                &vals,
                "%",
            ),
        }
    });
    let cnt58 = e3_svgs.len() + e4_svgs.len();
    for s in e3_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    for s in e4_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage("S58", "svg_layers_and_cascade", t58.elapsed().as_secs_f64(), cnt58);

    let t59 = Instant::now();
    // E5 (192 SVGs): retrofit comparison (8 quakes x 4 soils x 3 crews x 2 metrics: loss & t90)
    let e5_svgs = parallel_map(&e3_tasks, ctx.workers, |&(qi, gi, ci)| {
        let mut v_loss = [0.0f64; 5];
        let mut v_t90 = [0.0f64; 5];
        let seed = derive_seed(59, (qi * 10 + gi) as u64);
        for ri in 0..5 {
            let dmg = sample_damage(city, &QUAKES[qi], &SOILS[gi], &RETROFITS[ri], seed);
            let r = simulate_recovery(city, &dmg, &DEP_CONFIGS[0], ci, &RESPONSE_CAPS[3], false);
            v_loss[ri] = r.weighted_loss_hr;
            v_t90[ri] = r.t90_hr;
        }
        let t1 = format!("E5 Loss {} {} {}", QUAKES[qi].code, SOILS[gi].code, CREW_POLICIES[ci].code);
        let s1 = SvgSpec {
            fam: "E5".into(),
            file: format!(
                "day010g_E5_loss_{}_{}_{}.svg",
                QUAKES[qi].code, SOILS[gi].code, CREW_POLICIES[ci].code
            ),
            title: t1.clone(),
            body: render_bar_svg(
                &t1,
                "Equal-budget R1..R4 vs R0 loss (hr)",
                &["R0", "R1", "R2", "R3", "R4"],
                &v_loss,
                "",
            ),
        };
        let t2 = format!("E5 T90 {} {} {}", QUAKES[qi].code, SOILS[gi].code, CREW_POLICIES[ci].code);
        let s2 = SvgSpec {
            fam: "E5".into(),
            file: format!(
                "day010g_E5_t90_{}_{}_{}.svg",
                QUAKES[qi].code, SOILS[gi].code, CREW_POLICIES[ci].code
            ),
            title: t2.clone(),
            body: render_bar_svg(&t2, "Time to 90% recovery (hr)", &["R0", "R1", "R2", "R3", "R4"], &v_t90, "h"),
        };
        [s1, s2]
    });
    let cnt59 = e5_svgs.len() * 2;
    for pair in e5_svgs {
        for s in pair {
            ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
        }
    }
    ctx.record_stage("S59", "svg_retrofit_comparisons", t59.elapsed().as_secs_f64(), cnt59);

    let t60 = Instant::now();
    // E6 (288 SVGs): recovery heatmaps (4 soils x 4 deps x 3 crews x 6 response caps)
    let q_ids60 = [0usize, 2, 4, 6, 7];
    let mut dmg60 = Vec::with_capacity(4 * 5 * 5);
    for gi in 0..4 {
        for &qi in &q_ids60 {
            let seed = derive_seed(60, (qi * 10 + gi) as u64);
            for ri in 0..5 {
                dmg60.push(sample_damage(city, &QUAKES[qi], &SOILS[gi], &RETROFITS[ri], seed));
            }
        }
    }
    let mut e6_tasks = Vec::with_capacity(288);
    for gi in 0..4 {
        for di in 0..4 {
            for ci in 0..3 {
                for pi in 0..6 {
                    e6_tasks.push((gi, di, ci, pi));
                }
            }
        }
    }
    let e6_svgs = parallel_map(&e6_tasks, ctx.workers, |&(gi, di, ci, pi)| {
        let mut grid = vec![vec![0.0f64; 5]; q_ids60.len()];
        for row_i in 0..q_ids60.len() {
            for ri in 0..5 {
                let dmg = &dmg60[(gi * q_ids60.len() + row_i) * 5 + ri];
                let r = simulate_recovery(city, dmg, &DEP_CONFIGS[di], ci, &RESPONSE_CAPS[pi], false);
                grid[row_i][ri] = r.weighted_loss_hr;
            }
        }
        let t = format!(
            "E6 Matrix {} {} {} {}",
            SOILS[gi].code, DEP_CONFIGS[di].code, CREW_POLICIES[ci].code, RESPONSE_CAPS[pi].code
        );
        SvgSpec {
            fam: "E6".into(),
            file: format!(
                "day010g_E6_mat_{}_{}_{}_{}.svg",
                SOILS[gi].code, DEP_CONFIGS[di].code, CREW_POLICIES[ci].code, RESPONSE_CAPS[pi].code
            ),
            title: t.clone(),
            body: render_heatmap_svg(
                &t,
                "Weighted loss (hr) Quake x Retrofit",
                &["Q0", "Q2", "Q4", "Q6", "Q7"],
                &["R0", "R1", "R2", "R3", "R4"],
                &grid,
                0.0,
                1200.0,
            ),
        }
    });
    let cnt60 = e6_svgs.len();
    for s in e6_svgs {
        ctx.write_svg(&s.fam, &s.file, &s.title, s.body);
    }
    ctx.record_stage("S60", "svg_recovery_matrices", t60.elapsed().as_secs_f64(), cnt60);

    let t61 = Instant::now();
    // E7 (128 SVGs: 32 sentinels x 4) + E8 (160 SVGs: 8 quakes x 5 retrofits x 4 soils) = 288 SVGs
    let mut cnt61 = 0usize;
    for (cid, tup) in SENTINELS_10G.iter().enumerate() {
        let mut means = [0.0f64; 5];
        let mut los = [0.0f64; 5];
        let mut his = [0.0f64; 5];
        for ri in 0..5 {
            let (mu, lo, hi) = ci95(&grid_loss[cid][ri]);
            means[ri] = mu;
            los[ri] = lo;
            his[ri] = hi;
        }
        let t1 = format!("E7 CRN CI95 SN{:02}", cid + 1);
        ctx.write_svg(
            "E7",
            &format!("day010g_E7_ci_SN{:02}.svg", cid + 1),
            &t1,
            render_ci_svg(
                &t1,
                "95% CI loss R0..R4 (n=128)",
                &["R0", "R1", "R2", "R3", "R4"],
                &means,
                &los,
                &his,
            ),
        );

        let mut c_m = [0.0f64; 4];
        let mut c_l = [0.0f64; 4];
        let mut c_h = [0.0f64; 4];
        for ri in 1..=4 {
            let diffs: Vec<f64> = (0..n_reps).map(|rep| grid_loss[cid][ri][rep] - grid_loss[cid][0][rep]).collect();
            let (mu, lo, hi) = ci95(&diffs);
            c_m[ri - 1] = mu;
            c_l[ri - 1] = lo;
            c_h[ri - 1] = hi;
        }
        let t2 = format!("E7 Contrast SN{:02}", cid + 1);
        ctx.write_svg(
            "E7",
            &format!("day010g_E7_con_SN{:02}.svg", cid + 1),
            &t2,
            render_ci_svg(
                &t2,
                "Paired CRN delta vs R0 (hr)",
                &["R1-R0", "R2-R0", "R3-R0", "R4-R0"],
                &c_m,
                &c_l,
                &c_h,
            ),
        );

        let dmg = sample_damage(
            city,
            &QUAKES[tup[0]],
            &SOILS[tup[1]],
            &RETROFITS[tup[2]],
            derive_seed(49, cid as u64),
        );
        let rec = simulate_recovery(city, &dmg, &DEP_CONFIGS[tup[3]], tup[4], &RESPONSE_CAPS[tup[5]], true);
        let tr = rec.trace.as_ref().unwrap();
        let t3 = format!("E7 Timeline SN{:02}", cid + 1);
        ctx.write_svg(
            "E7",
            &format!("day010g_E7_tl_SN{:02}.svg", cid + 1),
            &t3,
            render_timeline_svg(
                &t3,
                "48-step recovery (%)",
                &[&tr.fac_active_pct, &tr.road_access_pct, &tr.power_avail_pct],
                &["Fac", "Road", "Power"],
            ),
        );

        let t4 = format!("E7 Districts SN{:02}", cid + 1);
        ctx.write_svg(
            "E7",
            &format!("day010g_E7_dst_SN{:02}.svg", cid + 1),
            &t4,
            render_bar_svg(&t4, "District loss (hr)", &["D0", "D1", "D2", "D3"], &rec.district_loss_hr, ""),
        );
        cnt61 += 4;
    }
    let mut e8_tasks = Vec::with_capacity(160);
    for qi in 0..8 {
        for ri in 0..5 {
            for gi in 0..4 {
                e8_tasks.push((qi, ri, gi));
            }
        }
    }
    let e8_svgs = parallel_map(&e8_tasks, ctx.workers, |&(qi, ri, gi)| {
        let dmg = sample_damage(
            city,
            &QUAKES[qi],
            &SOILS[gi],
            &RETROFITS[ri],
            derive_seed(61, (qi * 10 + gi) as u64),
        );
        let rec = simulate_recovery(city, &dmg, &DEP_CONFIGS[0], 2, &RESPONSE_CAPS[3], false);
        let t = format!("E8 Equity {} {} {}", QUAKES[qi].code, RETROFITS[ri].code, SOILS[gi].code);
        let sub = format!(
            "Jain={:.4} Gini={:.4} Disp={:.1}h",
            rec.jain_district, rec.gini_district, rec.disparity_hr
        );
        SvgSpec {
            fam: "E8".into(),
            file: format!("day010g_E8_eq_{}_{}_{}.svg", QUAKES[qi].code, RETROFITS[ri].code, SOILS[gi].code),
            title: t.clone(),
            body: render_bar_svg(&t, &sub, &["D0", "D1", "D2", "D3"], &rec.district_loss_hr, ""),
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
        .map(|&(k, st, ref meas, thr)| vec![k.to_string(), st.to_string(), meas.clone(), thr.to_string()])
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
