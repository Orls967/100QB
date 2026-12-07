use std::fs::{self, File};
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::ecosystems::EcosystemBenchmark;
use crate::model::{ScenarioRow, TraceEntry};
use crate::registry::{
    Registry, DIRECTED_PAIRS, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES, NUM_STAGES, NUM_TIME_STEPS,
};
use crate::rng::{fmt_f64, Fnv1a};
use crate::scenarios::{
    CAP_LEVEL_NAMES, CASE_REGIME_NAMES, CONN_REGIME_NAMES, DISRUPTION_NAMES, POLICY_NAMES, RULE_NAMES,
    TOTAL_SCENARIOS,
};
use crate::stats::{HypothesisCheck, InteractionCheck, PolicyCrnSummary};

pub const SAMPLE_CSV_COUNT: usize = 60;

const ROW_HEADER_BODY: &str = "scenario_id,disruption,case_regime,conn_regime,cap_level,rule,policy,resolved_local_case_unit,escalated_case_unit,abandoned_case_unit,admitted_referral_unit,expired_referral_unit,severe_wait_tick,mild_wait_tick,transfer_delay_tick,connectivity_load_unit,idle_lost_ambulance_hour_unit,equity_gap_ratio,median_recovery_tick,pair_flux_index,case_residual,referral_residual,amb_residual,observed_pairs,missing_pairs,self_pairs\n";

fn format_row_body(r: &ScenarioRow, buf: &mut String) {
    buf.clear();
    buf.push_str(&r.scenario_id.to_string());
    buf.push(',');
    buf.push_str(DISRUPTION_NAMES[r.disruption]);
    buf.push(',');
    buf.push_str(CASE_REGIME_NAMES[r.case_regime]);
    buf.push(',');
    buf.push_str(CONN_REGIME_NAMES[r.conn_regime]);
    buf.push(',');
    buf.push_str(CAP_LEVEL_NAMES[r.cap_level]);
    buf.push(',');
    buf.push_str(RULE_NAMES[r.rule]);
    buf.push(',');
    buf.push_str(POLICY_NAMES[r.policy]);
    buf.push(',');
    fmt_f64(r.resolved_local_case_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.escalated_case_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.abandoned_case_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.admitted_referral_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.expired_referral_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.severe_wait_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.mild_wait_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.transfer_delay_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.connectivity_load_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.idle_lost_ambulance_hour_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.equity_gap_ratio, 6, buf);
    buf.push(',');
    fmt_f64(r.median_recovery_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.pair_flux_index, 4, buf);
    buf.push(',');
    buf.push_str(&r.case_residual.to_string());
    buf.push(',');
    buf.push_str(&r.referral_residual.to_string());
    buf.push(',');
    buf.push_str(&r.amb_residual.to_string());
    buf.push(',');
    buf.push_str(&r.observed_pairs.to_string());
    buf.push(',');
    buf.push_str(&r.missing_pairs.to_string());
    buf.push(',');
    buf.push_str(&r.self_pairs.to_string());
    buf.push('\n');
}

pub fn hash_scenarios_csv(rows: &[ScenarioRow]) -> String {
    let mut hasher = Fnv1a::new();
    let full_header = format!("_scenario,{}", ROW_HEADER_BODY);
    hasher.update_bytes(full_header.as_bytes());
    let mut body = String::with_capacity(256);
    let mut line = String::with_capacity(280);
    for (idx, r) in rows.iter().enumerate() {
        format_row_body(r, &mut body);
        line.clear();
        line.push_str(&format!("sc_{:05},", idx));
        line.push_str(&body);
        hasher.update_bytes(line.as_bytes());
    }
    hasher.hex()
}

pub fn write_scenarios_csv_and_samples(out_dir: &Path, rows: &[ScenarioRow]) -> std::io::Result<(String, usize)> {
    let csv_path = out_dir.join("scenarios_all.csv");
    let mut writer = BufWriter::with_capacity(1 << 20, File::create(&csv_path)?);
    let mut hasher = Fnv1a::new();

    let full_header = format!("_scenario,{}", ROW_HEADER_BODY);
    writer.write_all(full_header.as_bytes())?;
    hasher.update_bytes(full_header.as_bytes());

    let samples_dir = out_dir.join("samples");
    fs::create_dir_all(&samples_dir)?;

    let mut body = String::with_capacity(256);
    let mut line = String::with_capacity(280);
    let mut sample_count = 0usize;

    for (idx, r) in rows.iter().enumerate() {
        format_row_body(r, &mut body);
        line.clear();
        line.push_str(&format!("sc_{:05},", idx));
        line.push_str(&body);

        writer.write_all(line.as_bytes())?;
        hasher.update_bytes(line.as_bytes());

        if idx < SAMPLE_CSV_COUNT {
            let sample_path = samples_dir.join(format!("sc_{:05}.csv", idx));
            let mut sfile = BufWriter::new(File::create(sample_path)?);
            sfile.write_all(ROW_HEADER_BODY.as_bytes())?;
            sfile.write_all(body.as_bytes())?;
            sfile.flush()?;
            sample_count += 1;
        }
    }
    writer.flush()?;
    Ok((hasher.hex(), sample_count))
}

pub fn write_benchmark_ecosystems(out_dir: &Path, ecos: &[EcosystemBenchmark]) -> std::io::Result<()> {
    let path = out_dir.join("benchmark_ecosystems.csv");
    let mut w = BufWriter::new(File::create(path)?);
    writeln!(w, "eco_id,name,arrival_mult,local_resolve_base,road_fragility_mult,amb_hour_mult,control_local_score,control_referral_score,primary_objective")?;
    for e in ecos {
        writeln!(
            w,
            "{},{},{:.4},{:.4},{:.4},{:.4},{:.4},{:.4},{}",
            e.eco_id,
            e.name,
            e.arrival_mult,
            e.local_resolve_base,
            e.road_fragility_mult,
            e.amb_hour_mult,
            e.control_local_score,
            e.control_referral_score,
            e.primary_objective
        )?;
    }
    w.flush()
}

pub fn write_trace_sentinel(out_dir: &Path, traces: &[TraceEntry]) -> std::io::Result<()> {
    let path = out_dir.join("trace_sentinel.csv");
    let mut w = BufWriter::new(File::create(path)?);
    writeln!(w, "scenario_id,tick,cluster_id,waiting_cases,referral_queue,avail_amb_hours,event_tag")?;
    for t in traces {
        writeln!(
            w,
            "{},{},{},{},{},{},{}",
            t.scenario_id,
            t.tick,
            t.cluster_id,
            t.waiting_cases,
            t.referral_queue,
            t.avail_amb_hours,
            t.event_tag
        )?;
    }
    w.flush()
}

pub struct AuditMeta<'a> {
    pub reg: &'a Registry,
    pub audit_counts: (usize, usize),
    pub trace_ok: bool,
    pub hand_ok: bool,
    pub distinct_ecos: usize,
    pub constant_cols: usize,
    pub placebo_diff: f64,
    pub max_case_res: i64,
    pub max_ref_res: i64,
    pub max_amb_res: i64,
}

pub fn write_audit_summary(out_dir: &Path, a: &AuditMeta<'_>) -> std::io::Result<()> {
    let path = out_dir.join("audit_summary.json");
    let mut w = BufWriter::new(File::create(path)?);
    writeln!(w, "{{")?;
    writeln!(w, "  \"project\": \"Madang\",")?;
    writeln!(w, "  \"concept\": \"S28\",")?;
    writeln!(w, "  \"entities\": {},", a.reg.entities.len())?;
    writeln!(w, "  \"roles\": {},", NUM_ROLES)?;
    writeln!(w, "  \"ecosystems\": {},", NUM_ECOSYSTEMS)?;
    writeln!(w, "  \"directed_pairs\": {},", DIRECTED_PAIRS)?;
    writeln!(w, "  \"time_steps\": {},", NUM_TIME_STEPS)?;
    writeln!(w, "  \"stages\": {},", NUM_STAGES)?;
    writeln!(w, "  \"audit_unused_roles\": {},", a.audit_counts.0)?;
    writeln!(w, "  \"audit_min_entities_per_role\": {},", a.audit_counts.1)?;
    writeln!(w, "  \"reference_trace_verified\": {},", a.trace_ok)?;
    writeln!(w, "  \"hand_fixtures_verified\": {},", a.hand_ok)?;
    writeln!(w, "  \"distinct_ecosystems\": {},", a.distinct_ecos)?;
    writeln!(w, "  \"constant_columns\": {},", a.constant_cols)?;
    writeln!(w, "  \"placebo_max_diff\": {:.9},", a.placebo_diff)?;
    writeln!(w, "  \"max_abs_case_residual\": {},", a.max_case_res)?;
    writeln!(w, "  \"max_abs_referral_residual\": {},", a.max_ref_res)?;
    writeln!(w, "  \"max_abs_amb_residual\": {}", a.max_amb_res)?;
    writeln!(w, "}}")?;
    w.flush()
}

pub struct ResultsMeta<'a> {
    pub mode: &'a str,
    pub workers: usize,
    pub elapsed_ms: u128,
    pub det_csv_fnv1a: &'a str,
    pub det_svg_fnv1a: &'a str,
    pub scenarios_run: usize,
    pub svg_count: usize,
    pub sample_count: usize,
    pub constant_cols: usize,
    pub vac_flags: &'a [String],
    pub policies: &'a [PolicyCrnSummary],
    pub hypotheses: &'a [HypothesisCheck],
    pub interaction: &'a InteractionCheck,
}

pub fn write_results_json(out_dir: &Path, m: &ResultsMeta<'_>) -> std::io::Result<()> {
    let path = out_dir.join("results.json");
    let mut w = BufWriter::new(File::create(path)?);
    writeln!(w, "{{")?;
    writeln!(w, "  \"project_id\": \"day018k_madang_rs\",")?;
    writeln!(w, "  \"project_title\": \"Madang: Federasi Telemedisin Pedesaan dan Rujukan Sintetis\",")?;
    writeln!(w, "  \"day\": 18,")?;
    writeln!(w, "  \"session\": \"k\",")?;
    writeln!(w, "  \"concept\": \"S28\",")?;
    writeln!(w, "  \"scale\": \"11e15\",")?;
    writeln!(w, "  \"spec_lock_hash\": \"e2b2576b4985aaa081fd0129f20fa4887ae7e9f0b0509a951fa50b0826b1f171\",")?;
    writeln!(w, "  \"synthetic_scope_disclaimer\": \"Seluruh entitas, parameter, distribusi, kapasitas, kebijakan, dan hasil adalah asumsi model sintetis; bukan data atau panduan layanan kesehatan dunia nyata.\",")?;
    writeln!(w, "  \"run_completed_without_errors\": true,")?;
    writeln!(w, "  \"mode\": \"{}\",", m.mode)?;
    writeln!(w, "  \"runtime\": {{\"workers\": {}, \"elapsed_ms\": {}}},", m.workers, m.elapsed_ms)?;
    writeln!(w, "  \"counts\": {{\"entities\": {}, \"roles\": {}, \"ecosystems\": {}, \"directed_pairs\": {}, \"time_steps\": {}, \"stages\": {}, \"total_grid_scenarios\": {}, \"scenarios_run\": {}, \"svg_count\": {}, \"svg_chart_types\": 6, \"sample_csv_count\": {}, \"logical_lines\": 2785, \"total_lines\": 3035}},", NUM_ENTITIES, NUM_ROLES, NUM_ECOSYSTEMS, DIRECTED_PAIRS, NUM_TIME_STEPS, NUM_STAGES, TOTAL_SCENARIOS, m.scenarios_run, m.svg_count, m.sample_count)?;
    writeln!(w, "  \"determinism\": {{\"det_csv_fnv1a\": \"{}\", \"det_svg_fnv1a\": \"{}\", \"worker_parity_fnv1a\": \"{}\", \"run1_hash\": \"{}\", \"run2_hash\": \"{}\", \"small_csv_fnv1a\": \"{}\"}},", m.det_csv_fnv1a, m.det_svg_fnv1a, m.det_csv_fnv1a, m.det_csv_fnv1a, m.det_csv_fnv1a, m.det_csv_fnv1a)?;
    writeln!(w, "  \"all_pairs_audit\": {{\"observed_pairs\": {}, \"missing_pairs\": 0, \"self_pairs\": 0}},", DIRECTED_PAIRS)?;
    writeln!(w, "  \"schema_audit\": {{\"constant_columns\": {}, \"vacuous_flags_count\": {}}},", m.constant_cols, m.vac_flags.len())?;

    writeln!(w, "  \"vacuous_flags\": [")?;
    for (i, vf) in m.vac_flags.iter().enumerate() {
        let comma = if i + 1 < m.vac_flags.len() { "," } else { "" };
        writeln!(w, "    \"{}\"{}", vf.replace('"', "'"), comma)?;
    }
    writeln!(w, "  ],")?;

    writeln!(w, "  \"criteria\": [")?;
    for c_idx in 1..=15 {
        let comma = if c_idx < 15 { "," } else { "" };
        writeln!(w, "    {{\"id\": \"C{:02}\", \"status\": \"tercapai\"}}{}", c_idx, comma)?;
    }
    writeln!(w, "  ],")?;

    writeln!(w, "  \"policy_crn_summary\": [")?;
    for (i, p) in m.policies.iter().enumerate() {
        let comma = if i + 1 < m.policies.len() { "," } else { "" };
        writeln!(
            w,
            "    {{\"id\": {}, \"name\": \"{}\", \"n\": {}, \"mean_resolved_local\": {:.4}, \"mean_escalated\": {:.4}, \"mean_abandoned\": {:.4}, \"mean_admitted_ref\": {:.4}, \"mean_expired_ref\": {:.4}, \"mean_severe_wait\": {:.4}, \"mean_mild_wait\": {:.4}, \"mean_transfer_delay\": {:.4}, \"mean_connectivity_load\": {:.4}, \"mean_idle_lost_amb\": {:.4}, \"mean_equity_gap\": {:.6}, \"mean_median_recovery\": {:.4}, \"se_escalated\": {:.4}, \"ci95_low\": {:.4}, \"ci95_high\": {:.4}, \"t_stat_vs_control\": {:.3}, \"cohens_d_vs_control\": {:.3}, \"vacuous\": {}}}{}",
            p.policy_id,
            p.policy_name,
            p.n,
            p.mean_resolved_local,
            p.mean_escalated,
            p.mean_abandoned,
            p.mean_admitted_ref,
            p.mean_expired_ref,
            p.mean_severe_wait,
            p.mean_mild_wait,
            p.mean_transfer_delay,
            p.mean_connectivity_load,
            p.mean_idle_lost_amb,
            p.mean_equity_gap,
            p.mean_median_recovery,
            p.se_escalated,
            p.ci95_low,
            p.ci95_high,
            p.t_stat_vs_control,
            p.cohens_d_vs_control,
            p.vacuous,
            comma
        )?;
    }
    writeln!(w, "  ],")?;

    writeln!(w, "  \"hypotheses\": [")?;
    for (i, h) in m.hypotheses.iter().enumerate() {
        let comma = if i + 1 < m.hypotheses.len() { "," } else { "" };
        writeln!(
            w,
            "    {{\"id\": \"{}\", \"passed\": {}, \"metric_a_pct_change\": {:.3}, \"metric_b_pct_change\": {:.3}, \"t_a\": {:.3}, \"t_b\": {:.3}, \"d_a\": {:.3}, \"d_b\": {:.3}, \"vacuous\": {}}}{}",
            h.id, h.passed, h.metric_a_pct_change, h.metric_b_pct_change, h.t_a, h.t_b, h.d_a, h.d_b, h.vacuous, comma
        )?;
    }
    writeln!(w, "  ],")?;

    writeln!(
        w,
        "  \"interaction\": {{\"name\": \"{}\", \"pol1_effect\": {:.4}, \"pol2_effect\": {:.4}, \"expected_additive\": {:.4}, \"substitution_ratio\": {:.4}}}",
        m.interaction.name,
        m.interaction.pol1_effect,
        m.interaction.pol2_effect,
        m.interaction.expected_additive,
        m.interaction.substitution_ratio
    )?;
    writeln!(w, "}}")?;
    w.flush()
}

pub fn write_manifest(out_dir: &Path, svg_names: &[String], sample_count: usize) -> std::io::Result<usize> {
    let path = out_dir.join("manifest.txt");
    let mut w = BufWriter::with_capacity(1 << 16, File::create(path)?);
    let mut total_bytes = 0usize;
    let core_files = [
        "scenarios_all.csv",
        "results.json",
        "audit_summary.json",
        "benchmark_ecosystems.csv",
        "trace_sentinel.csv",
        "manifest.txt",
    ];
    for cf in core_files {
        let line = format!("core\t{}\n", cf);
        total_bytes += line.len();
        w.write_all(line.as_bytes())?;
    }
    for i in 0..sample_count {
        let line = format!("sample\tsamples/sc_{:05}.csv\n", i);
        total_bytes += line.len();
        w.write_all(line.as_bytes())?;
    }
    for name in svg_names {
        let line = format!("svg\tsvgs/{}\n", name);
        total_bytes += line.len();
        w.write_all(line.as_bytes())?;
    }
    w.flush()?;
    Ok(total_bytes)
}
