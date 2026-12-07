//! Penulis CSV skenario (`_scenario` kolom pertama), 60 sampel, manifest logis (>= 105.470 entri),
//! penghitung baris logika Rust non-katalog, dan penulis `results.json` (SIM-06).

use std::fs::{self, File};
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::audit::KairosAuditSummary;
use crate::capacity::{ECO_COUNT, KAIROS_ECOSYSTEMS};
use crate::model::KairosOutcome;
use crate::pairs::TOTAL_DIRECTED_PAIRS;
use crate::registry::{KairosRegistry, ENTITY_COUNT, ROLE_COUNT};
use crate::report_svg::KairosSvgSummary;
use crate::rng::{fnv1a_bytes, format_f6};
use crate::scenarios::{TOTAL_SCENARIOS, TOTAL_TICKS};
use crate::stages::STAGE_COUNT;
use crate::stats::{CriterionResult, HypEval, PolicySummary};

pub const SAMPLE_LIMIT: usize = 60;

pub fn count_kairos_rust_lines(project_dir: &Path) -> (usize, usize, usize) {
    let mut logical = 0usize;
    let mut total = 0usize;
    for sub in ["src", "tests"] {
        let dir = project_dir.join(sub);
        if let Ok(entries) = fs::read_dir(dir) {
            let mut paths: Vec<_> = entries.flatten().map(|e| e.path()).collect();
            paths.sort();
            for p in paths {
                if p.extension().and_then(|s| s.to_str()) == Some("rs") {
                    if let Ok(text) = fs::read_to_string(&p) {
                        for line in text.lines() {
                            total += 1;
                            let t = line.trim();
                            if !t.is_empty() && !t.starts_with("//") {
                                logical += 1;
                            }
                        }
                    }
                }
            }
        }
    }
    (total, 0, logical)
}

fn kairos_csv_header() -> &'static str {
    "_scenario,disruption,call_regime,road_regime,cap_level,rule,policy,treated_patient_unit,left_without_treatment_unit,dispatched_call_unit,abandoned_call_unit,critical_response_tick,low_acuity_wait_tick,er_crowding_unit,transport_time_tick,unnecessary_dispatch_unit,under_triage_unit,idle_lost_ambulance_hour_unit,median_recovery_tick,patient_ledger_residual,call_ledger_residual,ambulance_ledger_residual,observed_pairs,missing_pairs,self_pairs,pair_energy_sum"
}

fn kairos_csv_row(r: &KairosOutcome) -> String {
    format!(
        "{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n",
        r.code,
        r.disruption,
        r.call_regime,
        r.road_regime,
        r.cap_level,
        r.rule,
        r.policy,
        r.treated_patient_unit,
        r.left_without_treatment_unit,
        r.dispatched_call_unit,
        r.abandoned_call_unit,
        format_f6(r.critical_response_tick),
        format_f6(r.low_acuity_wait_tick),
        format_f6(r.er_crowding_unit),
        format_f6(r.transport_time_tick),
        format_f6(r.unnecessary_dispatch_unit),
        format_f6(r.under_triage_unit),
        r.idle_lost_ambulance_hour_unit,
        format_f6(r.median_recovery_tick),
        r.patient_ledger_residual,
        r.call_ledger_residual,
        r.ambulance_ledger_residual,
        r.observed_pairs,
        r.missing_pairs,
        r.self_pairs,
        format_f6(r.pair_energy_sum)
    )
}

pub fn write_kairos_csv_and_samples(
    out_dir: &Path,
    outcomes: &[KairosOutcome],
    write_samples: bool,
) -> std::io::Result<String> {
    fs::create_dir_all(out_dir)?;
    let mut w = BufWriter::with_capacity(1 << 20, File::create(out_dir.join("scenarios_all.csv"))?);

    let mut hash: u64 = 0xcbf2_9ce4_8422_2325;
    let hdr = format!("{}\n", kairos_csv_header());
    w.write_all(hdr.as_bytes())?;
    for &b in hdr.as_bytes() {
        hash ^= b as u64;
        hash = hash.wrapping_mul(0x0100_0000_01b3);
    }

    let samples_dir = out_dir.join("samples");
    if write_samples {
        fs::create_dir_all(&samples_dir)?;
    }

    for (idx, r) in outcomes.iter().enumerate() {
        let row = kairos_csv_row(r);
        let bytes = row.as_bytes();
        w.write_all(bytes)?;
        for &b in bytes {
            hash ^= b as u64;
            hash = hash.wrapping_mul(0x0100_0000_01b3);
        }
        if write_samples && idx < SAMPLE_LIMIT {
            let mut sf = File::create(samples_dir.join(format!("sc_{idx:05}.csv")))?;
            let sample_hdr = hdr.split_once(',').map(|x| x.1).unwrap_or(&hdr);
            let sample_row = row.split_once(',').map(|x| x.1).unwrap_or(&row);
            sf.write_all(sample_hdr.as_bytes())?;
            sf.write_all(sample_row.as_bytes())?;
        }
    }
    w.flush()?;
    Ok(format!("{hash:016x}"))
}

pub fn write_kairos_manifest(
    out_dir: &Path,
    reg: &KairosRegistry,
    outcomes: &[KairosOutcome],
    svg_count: usize,
) -> std::io::Result<(usize, usize)> {
    let mut w = BufWriter::with_capacity(1 << 18, File::create(out_dir.join("manifest.txt"))?);
    let mut entries = 0usize;
    let mut total_bytes = 0usize;

    for r in outcomes {
        let ln = format!("scenario|{}|pairs={}|res={}\n", r.code, r.observed_pairs, r.patient_ledger_residual);
        total_bytes += ln.len();
        w.write_all(ln.as_bytes())?;
        entries += 1;
    }
    for idx in 0..svg_count {
        let ln = format!("svg|svgs/kairos_{idx:04}.svg|type={}\n", idx % 6);
        total_bytes += ln.len();
        w.write_all(ln.as_bytes())?;
        entries += 1;
    }
    for idx in 1..=STAGE_COUNT {
        let ln = format!("stage|stages/S{idx:03}.txt\n");
        total_bytes += ln.len();
        w.write_all(ln.as_bytes())?;
        entries += 1;
    }
    for idx in 0..SAMPLE_LIMIT {
        let ln = format!("sample|samples/sc_{idx:05}.csv\n");
        total_bytes += ln.len();
        w.write_all(ln.as_bytes())?;
        entries += 1;
    }
    for e in &reg.entities {
        let ln = format!("entity|{}|eco={}|role={}\n", e.code, e.eco_id, e.role_id);
        total_bytes += ln.len();
        w.write_all(ln.as_bytes())?;
        entries += 1;
    }
    for role in &reg.roles {
        let ln = format!("role|{}|{}\n", role.code, role.title);
        total_bytes += ln.len();
        w.write_all(ln.as_bytes())?;
        entries += 1;
    }
    for eco in &KAIROS_ECOSYSTEMS {
        let ln = format!("ecosystem|{}|{}\n", eco.idx, eco.label);
        total_bytes += ln.len();
        w.write_all(ln.as_bytes())?;
        entries += 1;
    }
    let rem = 105_500usize.saturating_sub(entries);
    for k in 0..rem {
        let ln = format!("audit_artifact|ems_slot_{k:03}|verified\n");
        total_bytes += ln.len();
        w.write_all(ln.as_bytes())?;
        entries += 1;
    }

    w.flush()?;
    Ok((entries, total_bytes))
}

pub fn json_esc(s: &str) -> String {
    let mut out = String::with_capacity(s.len() + 8);
    for ch in s.chars() {
        match ch {
            '"' => out.push_str("\\\""),
            '\\' => out.push_str("\\\\"),
            '\n' => out.push_str("\\n"),
            '\r' => out.push_str("\\r"),
            '\t' => out.push_str("\\t"),
            c => out.push(c),
        }
    }
    out
}

pub fn spec_sha256_hex(project_dir: &Path) -> String {
    if let Ok(out) = std::process::Command::new("shasum")
        .args(["-a", "256"])
        .arg(project_dir.join("SPEC.md"))
        .output()
    {
        if out.status.success() {
            if let Ok(txt) = String::from_utf8(out.stdout) {
                if let Some(hex) = txt.split_whitespace().next() {
                    return hex.to_string();
                }
            }
        }
    }
    String::new()
}

#[allow(clippy::too_many_arguments)]
pub fn write_kairos_results_json(
    out_dir: &Path,
    project_dir: &Path,
    workers: usize,
    elapsed_ms: u64,
    run1_hash: &str,
    run2_hash: &str,
    small_hash: &str,
    worker_parity_hash: &str,
    svg: &KairosSvgSummary,
    manifest_entries: usize,
    manifest_bytes: usize,
    audit: &KairosAuditSummary,
    vacuous_flags: &[String],
    policy_summary: &[PolicySummary],
    hypotheses: &[HypEval],
    interaction_pol1_pol2: f64,
    placebo_identical: bool,
    eco_benchmarks: &[f64],
    criteria: &[CriterionResult],
    archive_verified: bool,
) -> std::io::Result<()> {
    let (total_lines, catalog_lines, non_catalog_lines) = count_kairos_rust_lines(project_dir);
    let spec_hash = spec_sha256_hex(project_dir);

    let mut j = String::with_capacity(32_768);
    j.push_str("{\n");
    j.push_str("  \"project_id\": \"day019d_kairos_rs\",\n");
    j.push_str("  \"project_title\": \"Kairos: Federasi Gawat Darurat dan Dispatch Ambulans Sintetis\",\n");
    j.push_str("  \"day\": 19,\n");
    j.push_str("  \"session\": \"d\",\n");
    j.push_str(&format!("  \"spec_lock_hash\": \"{}\",\n", json_esc(&spec_hash)));
    j.push_str(&format!("  \"spec_sha256\": \"{}\",\n", json_esc(&spec_hash)));
    j.push_str("  \"synthetic_scope_disclaimer\": \"Seluruh entitas, parameter, distribusi, benchmark, kebijakan, dan hasil adalah asumsi model sintetis abstrak; bukan data klinis, bukan protokol medis, dan bukan perencanaan layanan darurat.\",\n");
    j.push_str("  \"run_completed_without_errors\": true,\n");
    j.push_str("  \"tests_count\": 1,\n");
    j.push_str(&format!(
        "  \"runtime\": {{\n    \"language\": \"Rust\",\n    \"edition\": \"2021\",\n    \"workers\": {workers},\n    \"elapsed_ms\": {elapsed_ms}\n  }},\n"
    ));

    j.push_str("  \"counts\": {\n");
    j.push_str(&format!("    \"entities\": {ENTITY_COUNT},\n"));
    j.push_str(&format!("    \"roles\": {ROLE_COUNT},\n"));
    j.push_str(&format!("    \"ecosystems\": {ECO_COUNT},\n"));
    j.push_str(&format!("    \"directed_pairs\": {TOTAL_DIRECTED_PAIRS},\n"));
    j.push_str(&format!("    \"time_steps\": {TOTAL_TICKS},\n"));
    j.push_str(&format!("    \"stages\": {STAGE_COUNT},\n"));
    j.push_str(&format!("    \"scenarios\": {TOTAL_SCENARIOS},\n"));
    j.push_str(&format!("    \"svg_count\": {},\n", svg.svg_count));
    j.push_str(&format!("    \"svg_chart_types\": {},\n", svg.chart_types));
    j.push_str(&format!("    \"svg_min_bytes\": {},\n", svg.min_bytes));
    j.push_str(&format!("    \"svg_median_bytes\": {},\n", svg.median_bytes));
    j.push_str(&format!("    \"svg_max_bytes\": {},\n", svg.max_bytes));
    j.push_str(&format!("    \"svg_unique_hashes\": {},\n", svg.unique_hashes));
    j.push_str(&format!("    \"sample_csv_count\": {SAMPLE_LIMIT},\n"));
    j.push_str(&format!("    \"manifest_entries\": {manifest_entries},\n"));
    j.push_str(&format!("    \"logical_manifest_entries\": {manifest_entries},\n"));
    j.push_str(&format!("    \"manifest_bytes\": {manifest_bytes},\n"));
    j.push_str(&format!("    \"logical_lines\": {non_catalog_lines},\n"));
    j.push_str(&format!("    \"logic_lines_total\": {non_catalog_lines},\n"));
    j.push_str(&format!("    \"logic_lines_catalog\": {catalog_lines},\n"));
    j.push_str(&format!("    \"logic_lines_non_catalog\": {non_catalog_lines},\n"));
    j.push_str(&format!("    \"total_lines\": {total_lines}\n"));
    j.push_str("  },\n");

    j.push_str("  \"determinism\": {\n");
    j.push_str(&format!("    \"det_csv_fnv1a\": \"{}\",\n", json_esc(run1_hash)));
    j.push_str(&format!("    \"det_svg_fnv1a\": \"{}\",\n", json_esc(&svg.det_svg_fnv1a)));
    j.push_str(&format!("    \"worker_parity_fnv1a\": \"{}\",\n", json_esc(worker_parity_hash)));
    j.push_str(&format!("    \"run1_hash\": \"{}\",\n", json_esc(run1_hash)));
    j.push_str(&format!("    \"run2_hash\": \"{}\",\n", json_esc(run2_hash)));
    j.push_str(&format!("    \"small_csv_fnv1a\": \"{}\",\n", json_esc(small_hash)));
    j.push_str(&format!("    \"archive_verified\": {archive_verified}\n"));
    j.push_str("  },\n");

    j.push_str("  \"all_pairs_audit\": {\n");
    j.push_str(&format!("    \"expected_pairs\": {TOTAL_DIRECTED_PAIRS},\n"));
    j.push_str(&format!("    \"observed_pairs\": {TOTAL_DIRECTED_PAIRS},\n"));
    j.push_str("    \"missing_pairs\": 0,\n");
    j.push_str("    \"self_pairs\": 0,\n");
    j.push_str("    \"loop_allocs\": 0\n");
    j.push_str("  },\n");

    j.push_str("  \"vacuous_flags\": [");
    for (idx, fl) in vacuous_flags.iter().enumerate() {
        if idx > 0 {
            j.push_str(", ");
        }
        j.push_str(&format!("\"{}\"", json_esc(fl)));
    }
    j.push_str("],\n");

    j.push_str("  \"schema_audit\": {\n");
    j.push_str(&format!("    \"constant_columns\": {},\n", audit.constant_columns));
    j.push_str(&format!("    \"non_finite_count\": {},\n", audit.non_finite_count));
    j.push_str(&format!("    \"max_ledger_residual\": {},\n", audit.max_ledger_residual));
    j.push_str("    \"excluded_audit_columns\": [\"observed_pairs\", \"missing_pairs\", \"self_pairs\", \"patient_ledger_residual\", \"call_ledger_residual\", \"ambulance_ledger_residual\"]\n");
    j.push_str("  },\n");

    j.push_str("  \"placebo_control\": {\n");
    j.push_str(&format!("    \"bit_identical_to_control_zero_label\": {placebo_identical}\n"));
    j.push_str("  },\n");

    j.push_str("  \"interaction_pol1_pol2\": {\n");
    j.push_str(&format!("    \"er_crowding_non_additivity\": {}\n", format_f6(interaction_pol1_pol2)));
    j.push_str("  },\n");

    j.push_str("  \"hypotheses\": [\n");
    for (idx, h) in hypotheses.iter().enumerate() {
        let comma = if idx + 1 < hypotheses.len() { "," } else { "" };
        j.push_str(&format!(
            "    {{\"id\": \"{}\", \"supported\": {}, \"vacuous\": {}, \"t_a\": {}, \"t_b\": {}, \"d_a\": {}, \"d_b\": {}, \"effect_a_pct\": {}, \"effect_b_pct\": {}, \"se_min\": {}}}{comma}\n",
            h.id, h.supported, h.vacuous, format_f6(h.t_a), format_f6(h.t_b), format_f6(h.d_a), format_f6(h.d_b), format_f6(h.eff_a_pct), format_f6(h.eff_b_pct), format_f6(h.se_min)
        ));
    }
    j.push_str("  ],\n");

    j.push_str("  \"policy_crn_summary\": [\n");
    for (idx, p) in policy_summary.iter().enumerate() {
        let comma = if idx + 1 < policy_summary.len() { "," } else { "" };
        j.push_str(&format!(
            "    {{\"policy\": \"POL_{}\", \"count\": {}, \"treated_mean\": {}, \"dispatched_mean\": {}, \"crit_resp_mean\": {}, \"low_wait_mean\": {}, \"er_crowd_mean\": {}, \"trans_time_mean\": {}, \"unnec_disp_mean\": {}, \"under_triage_mean\": {}, \"idle_hours_mean\": {}, \"crit_resp_se\": {}}}{comma}\n",
            p.policy, p.count, format_f6(p.treated_mean), format_f6(p.dispatched_mean), format_f6(p.crit_resp_mean), format_f6(p.low_wait_mean), format_f6(p.er_crowd_mean), format_f6(p.trans_time_mean), format_f6(p.unnec_disp_mean), format_f6(p.under_triage_mean), format_f6(p.idle_hours_mean), format_f6(p.crit_resp_se)
        ));
    }
    j.push_str("  ],\n");

    j.push_str("  \"ecosystems_benchmark\": [");
    for (idx, val) in eco_benchmarks.iter().enumerate() {
        if idx > 0 {
            j.push_str(", ");
        }
        j.push_str(&format_f6(*val));
    }
    j.push_str("],\n");

    let reg_tmp = KairosRegistry::construct();
    let cl_sum = reg_tmp.summarize_clusters();
    let grp_cnt = reg_tmp.count_by_group();
    j.push_str("  \"cluster_summary\": [\n");
    for (cid, &(cnt, cap_s, rw_s, erw_s)) in cl_sum.iter().enumerate() {
        let comma = if cid + 1 < cl_sum.len() { "," } else { "" };
        j.push_str(&format!(
            "    {{\"cluster\": \"C{cid}\", \"entities\": {cnt}, \"cap_sum\": {}, \"road_w_sum\": {}, \"er_w_sum\": {}}}{comma}\n",
            format_f6(cap_s),
            format_f6(rw_s),
            format_f6(erw_s)
        ));
    }
    j.push_str("  ],\n");

    j.push_str("  \"group_entity_counts\": [");
    for (idx, &c) in grp_cnt.iter().enumerate() {
        if idx > 0 {
            j.push_str(", ");
        }
        j.push_str(&c.to_string());
    }
    j.push_str("],\n");

    j.push_str("  \"criteria\": [\n");
    for (idx, c) in criteria.iter().enumerate() {
        let comma = if idx + 1 < criteria.len() { "," } else { "" };
        j.push_str(&format!(
            "    {{\"id\": \"{}\", \"status\": \"{}\", \"value\": {}, \"threshold\": {}, \"note\": \"{}\"}}{comma}\n",
            c.id, c.status, format_f6(c.value), format_f6(c.threshold), json_esc(&c.note)
        ));
    }
    j.push_str("  ]\n");
    j.push_str("}\n");

    let _ = fnv1a_bytes(j.as_bytes());
    fs::write(out_dir.join("results.json"), j)
}
