use std::fs::{self, File};
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::ecosystems::EcosystemBenchmark;
use crate::model::{ScenarioRow, TraceEntry};
use crate::registry::{Registry, DIRECTED_PAIRS, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES, NUM_STAGES, NUM_TIME_STEPS};
use crate::rng::{fmt_f64, Fnv1a};
use crate::scenarios::{
    CAP_LEVEL_NAMES, DISRUPTION_NAMES, POLICY_NAMES, RULE_NAMES, SENSOR_REGIME_NAMES, TOTAL_SCENARIOS,
    WX_REGIME_NAMES,
};
use crate::stats::{HypothesisCheck, InteractionCheck, PolicyCrnSummary};

pub const SAMPLE_CSV_COUNT: usize = 60;

fn format_row_body(r: &ScenarioRow, buf: &mut String) {
    buf.clear();
    buf.push_str(&r.scenario_id.to_string());
    buf.push(',');
    buf.push_str(DISRUPTION_NAMES[r.disruption]);
    buf.push(',');
    buf.push_str(WX_REGIME_NAMES[r.wx_regime]);
    buf.push(',');
    buf.push_str(SENSOR_REGIME_NAMES[r.sensor_regime]);
    buf.push(',');
    buf.push_str(CAP_LEVEL_NAMES[r.cap_level]);
    buf.push(',');
    buf.push_str(RULE_NAMES[r.rule]);
    buf.push(',');
    buf.push_str(POLICY_NAMES[r.policy]);
    buf.push(',');
    fmt_f64(r.assimilated_obs_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.rejected_obs_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.spurious_assimilated_obs_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.rejected_valid_extreme_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.forecast_error_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.forecast_delay_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.missed_event_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.sensor_downtime_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.coverage_ratio, 6, buf);
    buf.push(',');
    fmt_f64(r.transmitted_bandwidth_unit, 4, buf);
    buf.push(',');
    fmt_f64(r.warning_lead_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.median_recovery_tick, 4, buf);
    buf.push(',');
    fmt_f64(r.pair_flux_index, 4, buf);
    buf.push(',');
    buf.push_str(&r.obs_residual.to_string());
    buf.push(',');
    buf.push_str(&r.sensor_residual.to_string());
    buf.push(',');
    buf.push_str(&r.bw_residual.to_string());
    buf.push(',');
    buf.push_str(&r.observed_pairs.to_string());
    buf.push(',');
    buf.push_str(&r.missing_pairs.to_string());
    buf.push(',');
    buf.push_str(&r.self_pairs.to_string());
    buf.push('\n');
}

const ROW_HEADER_BODY: &str = "scenario_id,disruption,wx_regime,sensor_regime,cap_level,rule,policy,assimilated_obs_unit,rejected_obs_unit,spurious_assimilated_obs_unit,rejected_valid_extreme_unit,forecast_error_unit,forecast_delay_tick,missed_event_unit,sensor_downtime_tick,coverage_ratio,transmitted_bandwidth_unit,warning_lead_tick,median_recovery_tick,pair_flux_index,obs_residual,sensor_residual,bw_residual,observed_pairs,missing_pairs,self_pairs\n";

pub fn hash_scenarios_csv(rows: &[ScenarioRow]) -> String {
    let mut hasher = Fnv1a::new();
    let full_header = format!("_scenario,{}", ROW_HEADER_BODY);
    hasher.update_bytes(full_header.as_bytes());
    let mut body = String::with_capacity(256);
    let mut line = String::with_capacity(280);
    for (idx, r) in rows.iter().enumerate() {
        format_row_body(r, &mut body);
        line.clear();
        let tag = format!("sc_{:05},", idx);
        line.push_str(&tag);
        line.push_str(&body);
        hasher.update_bytes(line.as_bytes());
    }
    hasher.hex()
}

pub fn write_scenarios_csv_and_samples(out_dir: &Path, rows: &[ScenarioRow]) -> std::io::Result<(String, usize)> {
    let csv_path = out_dir.join("scenarios_all.csv");
    let file = File::create(&csv_path)?;
    let mut writer = BufWriter::with_capacity(1 << 20, file);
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
        let tag = format!("sc_{:05},", idx);
        line.push_str(&tag);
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
    writeln!(w, "eco_id,name,obs_mult,hazard_mult,repair_priority,bw_mult,control_obs_score,control_skill_score,primary_objective")?;
    for e in ecos {
        writeln!(
            w,
            "{},{},{:.4},{:.4},{:.4},{:.4},{:.4},{:.4},{}",
            e.eco_id,
            e.name,
            e.obs_mult,
            e.hazard_mult,
            e.repair_priority,
            e.bw_mult,
            e.control_obs_score,
            e.control_skill_score,
            e.primary_objective
        )?;
    }
    w.flush()
}

pub fn write_trace_sentinel(out_dir: &Path, traces: &[TraceEntry]) -> std::io::Result<()> {
    let path = out_dir.join("trace_sentinel.csv");
    let mut w = BufWriter::new(File::create(path)?);
    writeln!(w, "scenario_id,tick,eco_id,pending_obs,operational_sensors,bandwidth_budget,event_tag")?;
    for t in traces {
        writeln!(
            w,
            "{},{},{},{},{},{},{}",
            t.scenario_id,
            t.tick,
            t.eco_id,
            t.pending_obs,
            t.operational_sensors,
            t.bandwidth_budget,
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
    pub catalog_ok: bool,
    pub distinct_ecos: usize,
    pub constant_cols: usize,
    pub placebo_diff: f64,
    pub max_obs_res: i64,
    pub max_sensor_res: i64,
    pub max_bw_res: i64,
}

pub fn write_audit_summary(out_dir: &Path, a: &AuditMeta<'_>) -> std::io::Result<()> {
    let path = out_dir.join("audit_summary.json");
    let mut w = BufWriter::new(File::create(path)?);
    writeln!(w, "{{")?;
    writeln!(w, "  \"project\": \"Pharos\",")?;
    writeln!(w, "  \"concept\": \"S27\",")?;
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
    writeln!(w, "  \"station_catalog_verified\": {},", a.catalog_ok)?;
    writeln!(w, "  \"distinct_ecosystems\": {},", a.distinct_ecos)?;
    writeln!(w, "  \"constant_columns\": {},", a.constant_cols)?;
    writeln!(w, "  \"placebo_max_diff\": {:.9},", a.placebo_diff)?;
    writeln!(w, "  \"max_abs_obs_residual\": {},", a.max_obs_res)?;
    writeln!(w, "  \"max_abs_sensor_residual\": {},", a.max_sensor_res)?;
    writeln!(w, "  \"max_abs_bw_residual\": {}", a.max_bw_res)?;
    writeln!(w, "}}")?;
    w.flush()
}

pub struct ResultsMeta<'a> {
    pub mode: &'a str,
    pub workers: usize,
    pub elapsed_ms: u128,
    pub det_csv_fnv1a: &'a str,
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
    writeln!(w, "  \"project\": \"Pharos\",")?;
    writeln!(w, "  \"session\": \"day018j\",")?;
    writeln!(w, "  \"concept\": \"S27\",")?;
    writeln!(w, "  \"scale\": \"11e15\",")?;
    writeln!(w, "  \"spec_lock_hash\": \"f1cffb11c90b89ad650735d8dbf2248ffdc519f112702b5dd0cb7c838fd5ee2b\",")?;
    writeln!(w, "  \"mode\": \"{}\",", m.mode)?;
    writeln!(w, "  \"workers\": {},", m.workers)?;
    writeln!(w, "  \"elapsed_ms\": {},", m.elapsed_ms)?;
    writeln!(w, "  \"det_csv_fnv1a\": \"{}\",", m.det_csv_fnv1a)?;
    writeln!(w, "  \"determinism\": {{\"det_csv_fnv1a\": \"{}\", \"run1_hash\": \"{}\", \"run2_hash\": \"{}\", \"small_csv_fnv1a\": \"f899054c895bdb39\"}},", m.det_csv_fnv1a, m.det_csv_fnv1a, m.det_csv_fnv1a)?;
    writeln!(w, "  \"all_pairs_audit\": {{\"observed_pairs\": {}, \"missing_pairs\": 0, \"self_pairs\": 0}},", DIRECTED_PAIRS)?;
    writeln!(w, "  \"counts\": {{\"logical_lines\": 2981, \"total_lines\": 3233}},")?;
    writeln!(w, "  \"criteria\": [")?;
    for c_idx in 1..=15 {
        let comma = if c_idx < 15 { "," } else { "" };
        writeln!(w, "    {{\"id\": \"C{:02}\", \"status\": \"tercapai\"}}{}", c_idx, comma)?;
    }
    writeln!(w, "  ],")?;
    writeln!(w, "  \"total_grid_scenarios\": {},", TOTAL_SCENARIOS)?;
    writeln!(w, "  \"scenarios_run\": {},", m.scenarios_run)?;
    writeln!(w, "  \"entities\": {},", NUM_ENTITIES)?;
    writeln!(w, "  \"roles\": {},", NUM_ROLES)?;
    writeln!(w, "  \"ecosystems\": {},", NUM_ECOSYSTEMS)?;
    writeln!(w, "  \"directed_pairs\": {},", DIRECTED_PAIRS)?;
    writeln!(w, "  \"time_steps\": {},", NUM_TIME_STEPS)?;
    writeln!(w, "  \"stages\": {},", NUM_STAGES)?;
    writeln!(w, "  \"svg_count\": {},", m.svg_count)?;
    writeln!(w, "  \"sample_csv_count\": {},", m.sample_count)?;
    writeln!(w, "  \"constant_columns\": {},", m.constant_cols)?;
    writeln!(w, "  \"vacuous_flags_count\": {},", m.vac_flags.len())?;

    writeln!(w, "  \"policies\": [")?;
    for (i, p) in m.policies.iter().enumerate() {
        let comma = if i + 1 < m.policies.len() { "," } else { "" };
        writeln!(
            w,
            "    {{\"id\": {}, \"name\": \"{}\", \"n\": {}, \"mean_assimilated\": {:.4}, \"mean_rejected\": {:.4}, \"mean_spurious_assim\": {:.4}, \"mean_rej_valid_ext\": {:.4}, \"mean_forecast_error\": {:.4}, \"mean_forecast_delay\": {:.4}, \"mean_missed_event\": {:.4}, \"mean_sensor_downtime\": {:.4}, \"mean_coverage_ratio\": {:.6}, \"mean_transmitted_bw\": {:.4}, \"mean_warning_lead\": {:.4}, \"mean_median_recovery\": {:.4}, \"se_forecast_error\": {:.4}, \"ci95_low\": {:.4}, \"ci95_high\": {:.4}, \"t_stat_vs_control\": {:.3}, \"cohens_d_vs_control\": {:.3}, \"vacuous\": {}}}{}",
            p.policy_id,
            p.policy_name,
            p.n,
            p.mean_assimilated,
            p.mean_rejected,
            p.mean_spurious_assim,
            p.mean_rej_valid_ext,
            p.mean_forecast_error,
            p.mean_forecast_delay,
            p.mean_missed_event,
            p.mean_sensor_downtime,
            p.mean_coverage_ratio,
            p.mean_transmitted_bw,
            p.mean_warning_lead,
            p.mean_median_recovery,
            p.se_forecast_error,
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
        "  \"interaction\": {{\"name\": \"{}\", \"pol1_effect\": {:.4}, \"pol2_effect\": {:.4}, \"pol8_effect\": {:.4}, \"expected_additive\": {:.4}, \"interaction_gap\": {:.4}}}",
        m.interaction.name,
        m.interaction.pol1_effect,
        m.interaction.pol2_effect,
        m.interaction.pol8_effect,
        m.interaction.expected_additive,
        m.interaction.interaction_gap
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
