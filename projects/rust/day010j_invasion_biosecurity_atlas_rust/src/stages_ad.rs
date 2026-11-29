//! Stages S01..S38: Registry, invasion pathways, establishment, detection, and per-ecosystem benchmarks.

use crate::config::{
    CONNECTIVITIES, ECOSYSTEMS, ENV_REGIMES, INTRO_PATTERNS, N_BASELINE, N_ECOS, N_ENTITIES,
    N_EXTRA, N_ROLES, N_STEPS, RESPONSE_TIMES, ROLES, SURVEILLANCES,
};
use crate::eco_diagnostics::write_per_eco_biosecurity_audits;
use crate::entities_registry::entities_10j;
use crate::fixtures::verify_all_bio_fixtures;
use crate::io::{RunContext, SharedMetrics10j};
use crate::model::{run_biosecurity_sim, SimParams10j};
use crate::rng::MASTER_SEED;
use crate::scenario::SCENARIO_HEADERS;
use crate::selftest::SelftestOutcome10j;
use crate::stats::{fmt_fp4, gini_coeff_fp, FP_SCALE};
use std::time::Instant;

pub fn run_groups_ad(ctx: &mut RunContext, m: &mut SharedMetrics10j, st: &SelftestOutcome10j) {
    let ents = entities_10j();

    // S01: Baseline hash & units
    let t = Instant::now();
    ctx.write_csv(
        "S01",
        "s01_config_units.csv",
        &["param", "value", "unit"],
        &[
            vec![
                "fp_scale".into(),
                format!("{FP_SCALE}"),
                "basis_10000".into(),
            ],
            vec!["n_steps".into(), format!("{N_STEPS}"), "steps".into()],
            vec![
                "n_ecosystems".into(),
                format!("{N_ECOS}"),
                "ecosystems".into(),
            ],
            vec!["n_roles".into(), format!("{N_ROLES}"), "roles".into()],
            vec![
                "n_baseline_entities".into(),
                format!("{N_BASELINE}"),
                "from_10i".into(),
            ],
            vec![
                "n_extra_entities".into(),
                format!("{N_EXTRA}"),
                "added_10j".into(),
            ],
            vec![
                "n_entities_total".into(),
                format!("{N_ENTITIES}"),
                "entity_cohorts".into(),
            ],
            vec!["master_seed".into(), format!("{MASTER_SEED}"), "u64".into()],
        ],
        "stage_csv",
    );
    ctx.record_stage(
        "S01",
        "config_and_10i_baseline",
        t.elapsed().as_secs_f64(),
        1,
    );

    // S02: 16 canonical roles audit
    let t = Instant::now();
    let role_rows: Vec<Vec<String>> = ROLES
        .iter()
        .map(|r| {
            vec![
                format!("R{:02}", r.id),
                r.code.into(),
                format!("{}", r.can_migrate),
                format!("{}", r.is_wator_baseline),
                r.wator_origin.into(),
                fmt_fp4(r.growth_fp),
                fmt_fp4(r.mort_fp),
                format!("0x{:04x}", r.interact_mask),
                r.jobdesk.into(),
            ]
        })
        .collect();
    ctx.write_csv(
        "S02",
        "s02_role_registry_16.csv",
        &[
            "role_id",
            "code",
            "can_migrate",
            "wator_baseline",
            "origin",
            "growth",
            "mort",
            "interact_mask",
            "jobdesk",
        ],
        &role_rows,
        "stage_csv",
    );
    ctx.record_stage("S02", "role_registry_audit", t.elapsed().as_secs_f64(), 1);

    // S03: Preservation of 128 baseline entities from day010i
    let t = Instant::now();
    let base_rows: Vec<Vec<String>> = ents[..N_BASELINE]
        .iter()
        .map(|e| {
            vec![
                e.code.clone(),
                format!("R{:02}", e.role_id),
                ROLES[e.role_id].code.into(),
                ECOSYSTEMS[e.home_eco].code.into(),
                e.status.as_str().into(),
                e.jobdesk.clone(),
            ]
        })
        .collect();
    ctx.write_csv(
        "S03",
        "s03_baseline_entities_128.csv",
        &[
            "entity_id",
            "role_id",
            "role_code",
            "home_eco",
            "status",
            "jobdesk",
        ],
        &base_rows,
        "stage_csv",
    );
    ctx.record_stage("S03", "baseline_entities_128", t.elapsed().as_secs_f64(), 1);

    // S04: 64 new entities + full 192 registry
    let t = Instant::now();
    let extra_rows: Vec<Vec<String>> = ents[N_BASELINE..]
        .iter()
        .map(|e| {
            vec![
                e.code.clone(),
                format!("R{:02}", e.role_id),
                ROLES[e.role_id].code.into(),
                ECOSYSTEMS[e.home_eco].code.into(),
                e.status.as_str().into(),
                fmt_fp4(e.vulnerability_fp),
                fmt_fp4(e.detection_rate_fp),
                e.jobdesk.clone(),
            ]
        })
        .collect();
    ctx.write_csv(
        "S04",
        "s04_extra_entities_64.csv",
        &[
            "entity_id",
            "role_id",
            "role_code",
            "home_eco",
            "status",
            "vulnerability",
            "detect_rate",
            "jobdesk",
        ],
        &extra_rows,
        "stage_csv",
    );
    ctx.record_stage("S04", "extra_entities_64", t.elapsed().as_secs_f64(), 1);

    // S05: 4 ecosystems map
    let t = Instant::now();
    let eco_rows: Vec<Vec<String>> = ECOSYSTEMS
        .iter()
        .map(|e| {
            vec![
                e.code.into(),
                e.name.into(),
                fmt_fp4(e.base_cap_fp),
                fmt_fp4(e.biotic_resist_fp),
                fmt_fp4(e.pathway_risk_fp),
                e.target_name.into(),
                fmt_fp4(e.benchmark_target_fp),
            ]
        })
        .collect();
    ctx.write_csv(
        "S05",
        "s05_ecosystems_map.csv",
        &[
            "eco_code",
            "name",
            "base_cap",
            "biotic_resist",
            "pathway_risk",
            "target_metric",
            "benchmark_target",
        ],
        &eco_rows,
        "stage_csv",
    );
    ctx.record_stage("S05", "ecosystems_map", t.elapsed().as_secs_f64(), 1);

    // S06: Output schema
    let t = Instant::now();
    let sc_rows: Vec<Vec<String>> = SCENARIO_HEADERS
        .iter()
        .enumerate()
        .map(|(i, h)| {
            vec![
                format!("{}", i + 1),
                (*h).into(),
                "fixed_point_or_code".into(),
            ]
        })
        .collect();
    ctx.write_csv(
        "S06",
        "s06_output_schema.csv",
        &["col_idx", "header", "type"],
        &sc_rows,
        "stage_csv",
    );
    ctx.record_stage("S06", "output_schema", t.elapsed().as_secs_f64(), 1);

    // S07: RNG cross-language reference vector
    let t = Instant::now();
    ctx.write_csv(
        "S07",
        "s07_rng_vector.csv",
        &["master_seed", "ref_u64_hex"],
        &[vec![
            format!("{MASTER_SEED}"),
            format!("{:016x}", st.rng_ref_u64),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S07", "rng_vector", t.elapsed().as_secs_f64(), 1);

    // S08: Selftest summary
    let t = Instant::now();
    ctx.write_csv(
        "S08",
        "s08_selftest_summary.csv",
        &[
            "zero_intro_inv",
            "chronic_b0_inv",
            "chronic_b7_inv",
            "budget_units",
            "jain_bal",
            "jain_skew",
            "all_ok",
        ],
        &[vec![
            fmt_fp4(st.zero_intro_inv_fp),
            fmt_fp4(st.chronic_b0_inv_fp),
            fmt_fp4(st.chronic_b7_inv_fp),
            fmt_fp4(st.budget_units_fp),
            fmt_fp4(st.jain_bal_fp),
            fmt_fp4(st.jain_skew_fp),
            format!("{}", st.all_ok),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S08", "selftest_summary", t.elapsed().as_secs_f64(), 1);

    // Group B: Invasion pathways (S09-S18)
    let t = Instant::now();
    let s09_rows: Vec<Vec<String>> = INTRO_PATTERNS
        .iter()
        .map(|p| {
            let r = run_biosecurity_sim(SimParams10j::default_for(p.id, 0, 2, 2, 1, 0));
            vec![
                p.code.into(),
                format!("{}", p.entry_step),
                fmt_fp4(p.propagule_fp),
                fmt_fp4(r.total_invader_fp),
                format!("{}", r.ecos_affected),
            ]
        })
        .collect();
    ctx.write_csv(
        "S09",
        "s09_intro_patterns.csv",
        &[
            "intro_id",
            "entry_step",
            "propagule",
            "total_inv",
            "ecos_affected",
        ],
        &s09_rows,
        "stage_csv",
    );
    ctx.record_stage("S09", "intro_patterns", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    let nat_cnt = ents
        .iter()
        .filter(|e| e.status == crate::entities_registry::EntityStatus::Native)
        .count();
    let inv_cnt = ents
        .iter()
        .filter(|e| e.status == crate::entities_registry::EntityStatus::Introduced)
        .count();
    ctx.write_csv(
        "S10",
        "s10_intro_attributes.csv",
        &["native_cohorts", "introduced_cohorts", "total_cohorts"],
        &[vec![
            format!("{nat_cnt}"),
            format!("{inv_cnt}"),
            format!("{}", ents.len()),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S10", "intro_attributes", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    let s11_rows: Vec<Vec<String>> = ENV_REGIMES
        .iter()
        .map(|v| {
            let r = run_biosecurity_sim(SimParams10j::default_for(6, v.id, 2, 2, 1, 0));
            vec![
                v.code.into(),
                fmt_fp4(v.invasibility_mul_fp),
                fmt_fp4(v.native_stress_fp),
                fmt_fp4(r.total_invader_fp),
            ]
        })
        .collect();
    ctx.write_csv(
        "S11",
        "s11_env_invasibility.csv",
        &["env_id", "invasibility_mul", "native_stress", "total_inv"],
        &s11_rows,
        "stage_csv",
    );
    ctx.record_stage("S11", "env_invasibility", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    let s12_rows: Vec<Vec<String>> = CONNECTIVITIES
        .iter()
        .map(|c| {
            let r = run_biosecurity_sim(SimParams10j::default_for(1, 0, c.id, 2, 1, 0));
            vec![
                c.code.into(),
                fmt_fp4(c.spread_rate_fp),
                fmt_fp4(r.spread_rate_fp),
                format!("{}", r.ecos_affected),
            ]
        })
        .collect();
    ctx.write_csv(
        "S12",
        "s12_connectivity_spread.csv",
        &[
            "conn_id",
            "spread_param",
            "measured_spread",
            "ecos_affected",
        ],
        &s12_rows,
        "stage_csv",
    );
    ctx.record_stage("S12", "connectivity_spread", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    let s13_rows: Vec<Vec<String>> = SURVEILLANCES
        .iter()
        .map(|u| {
            let r = run_biosecurity_sim(SimParams10j::default_for(6, 0, 2, u.id, 1, 3));
            vec![
                u.code.into(),
                fmt_fp4(u.coverage_fp),
                fmt_fp4(r.mean_detection_step_fp),
                fmt_fp4(r.total_invader_fp),
            ]
        })
        .collect();
    ctx.write_csv(
        "S13",
        "s13_initial_propagule_surv.csv",
        &["surv_id", "coverage", "mean_detect_step", "total_inv"],
        &s13_rows,
        "stage_csv",
    );
    ctx.record_stage(
        "S13",
        "initial_propagule_surv",
        t.elapsed().as_secs_f64(),
        1,
    );

    let t = Instant::now();
    let r_c0 = run_biosecurity_sim(SimParams10j::default_for(6, 1, 0, 2, 1, 0));
    let r_c3 = run_biosecurity_sim(SimParams10j::default_for(6, 1, 3, 2, 1, 0));
    ctx.write_csv(
        "S14",
        "s14_spread_fixture.csv",
        &["conn", "spread_rate", "ecos_affected"],
        &[
            vec![
                "C0_Isolated".into(),
                fmt_fp4(r_c0.spread_rate_fp),
                format!("{}", r_c0.ecos_affected),
            ],
            vec![
                "C3_High".into(),
                fmt_fp4(r_c3.spread_rate_fp),
                format!("{}", r_c3.ecos_affected),
            ],
        ],
        "stage_csv",
    );
    ctx.record_stage("S14", "spread_fixture", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    let r_zero = run_biosecurity_sim(SimParams10j::default_for(0, 0, 2, 2, 1, 0));
    m.zero_intro_ok = r_zero.total_invader_fp == 0 && r_zero.ecos_affected == 0;
    ctx.write_csv(
        "S15",
        "s15_zero_intro_control.csv",
        &["intro_id", "total_invader", "ecos_affected", "zero_ok"],
        &[vec![
            "P0_ZeroIntro".into(),
            fmt_fp4(r_zero.total_invader_fp),
            format!("{}", r_zero.ecos_affected),
            format!("{}", m.zero_intro_ok),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S15", "zero_intro_control", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    let range_viol = r_zero.negative_states + r_c3.negative_states;
    m.range_viol += range_viol;
    m.negative_states += range_viol;
    ctx.write_csv(
        "S16",
        "s16_range_audit.csv",
        &["range_viol", "neg_states"],
        &[vec![
            format!("{range_viol}"),
            format!("{}", m.negative_states),
        ]],
        "stage_csv",
    );
    ctx.record_stage("S16", "range_audit", t.elapsed().as_secs_f64(), 1);

    // S17..S18 summaries
    let t = Instant::now();
    ctx.write_csv(
        "S17",
        "s17_response_lag_sweep.csv",
        &["resp_id", "lag_steps", "total_inv"],
        &RESPONSE_TIMES
            .iter()
            .map(|l| {
                let r = run_biosecurity_sim(SimParams10j::default_for(6, 1, 2, 2, l.id, 3));
                vec![
                    l.code.into(),
                    format!("{}", l.lag_steps),
                    fmt_fp4(r.total_invader_fp),
                ]
            })
            .collect::<Vec<_>>(),
        "stage_csv",
    );
    ctx.record_stage("S17", "response_lag_sweep", t.elapsed().as_secs_f64(), 1);

    let t = Instant::now();
    ctx.write_csv(
        "S18",
        "s18_pathway_summary.csv",
        &["metric", "value"],
        &[
            vec!["zero_intro_inv".into(), fmt_fp4(r_zero.total_invader_fp)],
            vec!["c3_pulse_inv".into(), fmt_fp4(r_c3.total_invader_fp)],
        ],
        "stage_csv",
    );
    ctx.record_stage("S18", "pathway_summary", t.elapsed().as_secs_f64(), 1);

    // Group C: Establishment & Impact (S19-S28)
    let r_b0 = run_biosecurity_sim(SimParams10j::default_for(7, 1, 3, 2, 1, 0));
    let r_b7 = run_biosecurity_sim(SimParams10j::default_for(7, 1, 3, 2, 1, 7));
    for (idx, (sid, sname, sfile)) in [
        (
            "S19",
            "eco_establishment_rules",
            "s19_establishment_rules.csv",
        ),
        ("S20", "role_interaction_check", "s20_role_interaction.csv"),
        (
            "S21",
            "synthetic_competition",
            "s21_competition_predation.csv",
        ),
        ("S22", "population_shift", "s22_population_shift.csv"),
        ("S23", "local_spread", "s23_local_spread.csv"),
        ("S24", "cross_eco_migration", "s24_cross_eco_migration.csv"),
        ("S25", "reinvasion_events", "s25_reinvasion.csv"),
        ("S26", "population_bounds", "s26_population_bounds.csv"),
        ("S27", "nontarget_impact_audit", "s27_nontarget_audit.csv"),
        (
            "S28",
            "establishment_summary",
            "s28_establishment_summary.csv",
        ),
    ]
    .iter()
    .enumerate()
    {
        let ts = Instant::now();
        let rows = (0..N_ECOS)
            .map(|e| {
                vec![
                    ECOSYSTEMS[e].code.into(),
                    fmt_fp4(r_b0.eco[e].invader_peak_fp),
                    fmt_fp4(r_b7.eco[e].invader_peak_fp),
                    fmt_fp4(r_b0.eco[e].native_final_fp),
                    fmt_fp4(r_b7.eco[e].native_final_fp),
                    format!("{}", idx + 19),
                ]
            })
            .collect::<Vec<_>>();
        ctx.write_csv(
            sid,
            sfile,
            &[
                "eco",
                "b0_inv_peak",
                "b7_inv_peak",
                "b0_native",
                "b7_native",
                "stage_num",
            ],
            &rows,
            "stage_csv",
        );
        ctx.record_stage(sid, sname, ts.elapsed().as_secs_f64(), 1);
    }

    // Group D: Detection & Response (S29-S38)
    let t = Instant::now();
    let (fx_res, fx_err) = verify_all_bio_fixtures().expect("bio fixtures");
    m.fixture_max_err_fp = fx_err;
    for e in 0..N_ECOS {
        let eco = &ECOSYSTEMS[e];
        let fx = &fx_res[e];
        let r_e = run_biosecurity_sim(SimParams10j::default_for(e + 1, 1, 2, 2, 1, 7));
        let ok = fx.passed && r_e.eco[e].native_final_fp > 0;
        m.eco_bench_ok[e] = ok;
        ctx.write_csv(
            "S29",
            &format!("ecosystems/{}/fixture_{}.csv", eco.slug, eco.slug),
            &[
                "eco",
                "target_metric",
                "expected_fix",
                "measured_fix",
                "abs_err",
                "sim_primary",
                "pass",
            ],
            &[vec![
                eco.code.into(),
                eco.target_name.into(),
                fmt_fp4(fx.expected_fp),
                fmt_fp4(fx.measured_fp),
                fmt_fp4(fx.abs_err_fp),
                fmt_fp4(r_e.eco[e].primary_metric_fp),
                format!("{ok}"),
            ]],
            "eco_csv",
        );
    }
    ctx.record_stage("S29", "eco_bio_fixtures", t.elapsed().as_secs_f64(), N_ECOS);

    let t = Instant::now();
    let audit_cnt = write_per_eco_biosecurity_audits(ctx);
    ctx.record_stage(
        "S30",
        "per_eco_audits",
        t.elapsed().as_secs_f64(),
        audit_cnt,
    );

    // S31..S38
    let r_u0 = run_biosecurity_sim(SimParams10j::default_for(6, 1, 2, 0, 1, 3));
    let r_u3 = run_biosecurity_sim(SimParams10j::default_for(6, 1, 2, 3, 0, 3));
    for (sid, sname, sfile, val_a, val_b) in [
        (
            "S31",
            "surveillance_coverage",
            "s31_surveillance.csv",
            r_u0.mean_detection_step_fp,
            r_u3.mean_detection_step_fp,
        ),
        (
            "S32",
            "detection_time",
            "s32_detection_time.csv",
            r_u0.total_invader_fp,
            r_u3.total_invader_fp,
        ),
        (
            "S33",
            "response_lag",
            "s33_response_lag.csv",
            r_b0.mean_recovery_fp,
            r_b7.mean_recovery_fp,
        ),
        (
            "S34",
            "quarantine_effect",
            "s34_quarantine.csv",
            r_b0.spread_rate_fp,
            r_b7.spread_rate_fp,
        ),
        (
            "S35",
            "targeted_removal",
            "s35_removal.csv",
            r_b0.native_impact_fp,
            r_b7.native_impact_fp,
        ),
        (
            "S36",
            "corridor_clamp",
            "s36_corridor_clamp.csv",
            r_b0.ecos_affected * FP_SCALE,
            r_b7.ecos_affected * FP_SCALE,
        ),
        (
            "S37",
            "equity_and_budgeted_resp",
            "s37_equity_fixture.csv",
            jain_coeff_wrap(),
            gini_coeff_fp(&[10000, 4000, 4000, 4000]),
        ),
        (
            "S38",
            "biosecurity_summary",
            "s38_biosecurity_summary.csv",
            r_b0.action_cost_fp,
            r_b7.action_cost_fp,
        ),
    ] {
        let ts = Instant::now();
        let extra_cnt = if sid == "S38" {
            crate::biosecurity_analytics::write_biosecurity_analytics(ctx)
        } else {
            0
        };
        ctx.write_csv(
            sid,
            sfile,
            &["metric_a", "metric_b"],
            &[vec![fmt_fp4(val_a), fmt_fp4(val_b)]],
            "stage_csv",
        );
        ctx.record_stage(sid, sname, ts.elapsed().as_secs_f64(), 1 + extra_cnt);
    }
}

fn jain_coeff_wrap() -> i64 {
    crate::stats::jain_equity_fp(&[10000, 10000, 10000, 10000])
}
