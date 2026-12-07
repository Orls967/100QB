//! Audit fixture hitung tangan, trace referensi & sentinel, pemeriksaan kolom konstan,
//! serta verifikasi batas metrik.

use std::fs::File;
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::crowd::{route_and_crowd_visitors, CrowdState};
use crate::impact::{accumulate_and_recover_impact, ImpactState};
use crate::model::ScenarioResult;
use crate::quota::{issue_and_allocate_quotas, QuotaState};
use crate::registry::Registry;
use crate::rng::fmt_f64_6;
use crate::scenarios::ScenarioParams;

#[derive(Clone, Debug)]
pub struct AuditSummary {
    pub hand_fixtures_ok: bool,
    pub constant_columns: usize,
    pub non_finite_count: usize,
    pub max_ledger_residual: i64,
    pub ref_trace_rows: usize,
    pub sentinel_trace_rows: usize,
}

pub fn verify_hand_fixtures() -> bool {
    let p0 = ScenarioParams::from_id(0);
    // Fixture 1: neraca pengunjung & kuota
    let mut qs = QuotaState::new(10, 12);
    issue_and_allocate_quotas(&mut qs, &p0, 0, 8, 10, 1.0);
    let q_ok = qs.v_ledger.residual() == 0 && qs.q_ledger.residual() == 0;

    // Fixture 2: perutean kerumunan positif
    let mut cs = CrowdState::new();
    route_and_crowd_visitors(&mut cs, &p0, 0, 0, qs.last_admitted, 1.0);
    let c_ok = cs.peak_crowd_unit > 0.0 && cs.peak_crowd_unit.is_finite();

    // Fixture 3: neraca kondisi habitat
    let mut imps = ImpactState::new(500);
    accumulate_and_recover_impact(&mut imps, &p0, 0, 0, cs.hotspot_visitors, cs.secondary_visitors, 1.0);
    let h_ok = imps.ledger.residual() == 0 && imps.hotspot_impact_unit >= 0.0;

    // Fixture 4: POL_3 menurunkan hotspot_visitors dibanding POL_0
    let p3 = ScenarioParams::from_id(3);
    let mut cs0 = CrowdState::new();
    let mut cs3 = CrowdState::new();
    route_and_crowd_visitors(&mut cs0, &p0, 5, 0, 20, 1.0);
    route_and_crowd_visitors(&mut cs3, &p3, 5, 0, 20, 1.0);
    let pol3_ok = cs3.hotspot_visitors < cs0.hotspot_visitors && cs3.secondary_visitors > cs0.secondary_visitors;

    // Fixture 5: POL_1 menerbitkan kuota lebih ketat dibanding POL_0
    let p1 = ScenarioParams::from_id(1);
    let mut qs0 = QuotaState::new(10, 12);
    let mut qs1 = QuotaState::new(10, 12);
    issue_and_allocate_quotas(&mut qs0, &p0, 2, 12, 14, 1.0);
    issue_and_allocate_quotas(&mut qs1, &p1, 2, 12, 14, 1.0);
    let pol1_ok = qs1.q_ledger.issued_quota_unit <= qs0.q_ledger.issued_quota_unit
        && qs1.v_ledger.residual() == 0
        && qs1.q_ledger.residual() == 0;

    // Fixture 6: POL_5 meningkatkan pemulihan habitat dibanding POL_0
    let p5 = ScenarioParams::from_id(5);
    let mut im0 = ImpactState::new(400);
    let mut im5 = ImpactState::new(400);
    accumulate_and_recover_impact(&mut im0, &p0, 3, 0, 10.0, 5.0, 1.0);
    accumulate_and_recover_impact(&mut im5, &p5, 3, 0, 10.0, 5.0, 1.0);
    let pol5_ok = im5.ledger.recovered_habitat_unit >= im0.ledger.recovered_habitat_unit
        && im5.ledger.residual() == 0;

    q_ok && c_ok && h_ok && pol3_ok && pol1_ok && pol5_ok
}

pub fn audit_scenario_results(results: &[ScenarioResult]) -> (usize, usize, i64) {
    if results.is_empty() {
        return (0, 0, 0);
    }

    let mut non_finite = 0usize;
    let mut max_res = 0i64;

    let extract = |r: &ScenarioResult| -> [f64; 12] {
        [
            r.admitted_visitor_unit as f64,
            r.turned_away_visitor_unit as f64,
            r.peak_crowd_unit,
            r.hotspot_impact_unit,
            r.secondary_impact_unit,
            r.habitat_recovery_unit as f64,
            r.degraded_habitat_unit as f64,
            r.quota_utilization_ratio,
            r.parking_overflow_unit,
            r.local_income_gap_ratio,
            r.median_recovery_tick,
            r.pair_energy_sum,
        ]
    };

    let mut mins = extract(&results[0]);
    let mut maxs = mins;

    for r in results {
        max_res = max_res
            .max(r.visitor_ledger_residual.abs())
            .max(r.quota_ledger_residual.abs())
            .max(r.habitat_ledger_residual.abs());
        let vals = extract(r);
        for (idx, &v) in vals.iter().enumerate() {
            if !v.is_finite() {
                non_finite += 1;
            }
            mins[idx] = mins[idx].min(v);
            maxs[idx] = maxs[idx].max(v);
        }
    }

    let mut constant_cols = 0usize;
    for idx in 0..mins.len() {
        if (maxs[idx] - mins[idx]).abs() < 1e-12 {
            constant_cols += 1;
        }
    }
    (constant_cols, non_finite, max_res)
}

pub fn verify_route_coverage(results: &[ScenarioResult]) -> (bool, [u64; 6]) {
    let mut totals = [0u64; 6];
    if results.is_empty() {
        return (false, totals);
    }
    for r in results {
        for (k, slot) in totals.iter_mut().enumerate() {
            *slot += r.pair_routes[k];
        }
    }
    let ok = totals.iter().all(|&v| v > 0);
    (ok, totals)
}

pub fn validate_scenario_bounds(results: &[ScenarioResult]) -> usize {
    let mut violations = 0usize;
    for r in results {
        if r.admitted_visitor_unit < 0 || r.turned_away_visitor_unit < 0 {
            violations += 1;
        }
        if r.habitat_recovery_unit < 0 || r.degraded_habitat_unit < 0 {
            violations += 1;
        }
        if r.peak_crowd_unit <= 0.0 || r.quota_utilization_ratio <= 0.0 || r.quota_utilization_ratio > 1.0 {
            violations += 1;
        }
        if r.local_income_gap_ratio < 0.0 || r.local_income_gap_ratio > 1.0 {
            violations += 1;
        }
        if r.median_recovery_tick < 0.0 || r.median_recovery_tick > 630.0 {
            violations += 1;
        }
    }
    violations
}

pub fn write_traces(
    out_dir: &Path,
    reg: &Registry,
    sentinel_results: &[ScenarioResult],
) -> std::io::Result<(usize, usize)> {
    let trace_dir = out_dir.join("traces");
    std::fs::create_dir_all(&trace_dir)?;

    let ref_path = trace_dir.join("trace_reference_summary.csv");
    let mut ref_w = BufWriter::new(File::create(&ref_path)?);
    writeln!(ref_w, "tick,season,entity_from,entity_to,route_kind,event")?;
    let mut ref_rows = 0usize;
    for tick in 0..630usize {
        let i = tick % reg.entities.len();
        let j = (tick * 13 + 7) % reg.entities.len();
        let (a, b) = if i == j { (i, (j + 1) % reg.entities.len()) } else { (i, j) };
        let rk = reg.classify_route(a, b);
        writeln!(
            ref_w,
            "{},{},{},{},{},tick_step",
            tick,
            tick / 210,
            reg.entities[a].code,
            reg.entities[b].code,
            rk.as_str()
        )?;
        ref_rows += 1;
    }
    ref_w.flush()?;

    let sent_path = trace_dir.join("trace_sentinel.csv");
    let mut sent_w = BufWriter::new(File::create(&sent_path)?);
    writeln!(
        sent_w,
        "scenario_id,policy,disruption,admitted,turned_away,peak_crowd,hotspot_imp,sec_imp,recovery,overflow"
    )?;
    let mut sent_rows = 0usize;
    for r in sentinel_results {
        writeln!(
            sent_w,
            "{},{},{},{},{},{},{},{},{},{}",
            r.scenario_id,
            r.policy,
            r.disruption,
            r.admitted_visitor_unit,
            r.turned_away_visitor_unit,
            fmt_f64_6(r.peak_crowd_unit),
            fmt_f64_6(r.hotspot_impact_unit),
            fmt_f64_6(r.secondary_impact_unit),
            r.habitat_recovery_unit,
            fmt_f64_6(r.parking_overflow_unit)
        )?;
        sent_rows += 1;
    }
    sent_w.flush()?;

    Ok((ref_rows, sent_rows))
}
