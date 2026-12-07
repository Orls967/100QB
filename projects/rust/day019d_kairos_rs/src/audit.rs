//! Audit fixture hitung tangan, trace referensi & sentinel, pemeriksaan kolom konstan,
//! serta verifikasi batas metrik S33 Kairos.

use std::fs::File;
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::dispatch::{answer_and_dispatch_calls, DispatchState};
use crate::model::KairosOutcome;
use crate::registry::KairosRegistry;
use crate::rng::format_f6;
use crate::scenarios::KairosScenario;
use crate::transport::{transport_and_handover, HandoverInput, TransportState};
use crate::triage::{triage_and_treat_patients, TriageState};

#[derive(Clone, Debug)]
pub struct KairosAuditSummary {
    pub hand_fixtures_ok: bool,
    pub constant_columns: usize,
    pub non_finite_count: usize,
    pub max_ledger_residual: i64,
    pub ref_trace_rows: usize,
    pub sentinel_trace_rows: usize,
}

pub fn verify_ems_fixtures() -> bool {
    let sc0 = KairosScenario::decode(0);
    let mut ts = TriageState::new(12);
    triage_and_treat_patients(&mut ts, &sc0, 0, 4, 6, 1.0);
    let p_ok = ts.ledger.residual() == 0 && ts.ledger.treated_patient_unit >= 0;

    let mut ds = DispatchState::new(10);
    answer_and_dispatch_calls(&mut ds, &sc0, 0, 8, 20, 1.0, 1.0);
    let c_ok = ds.ledger.residual() == 0 && ds.ledger.dispatched_call_unit >= 0;

    let mut tr = TransportState::new(20);
    transport_and_handover(
        &mut tr,
        &sc0,
        HandoverInput {
            tick: 0,
            dispatched_calls: ds.last_dispatched,
            replenish_base: 8,
            er_occupancy_ratio: 0.8,
            road_delay: 1.0,
            noise_factor: 1.0,
        },
    );
    let a_ok = tr.ledger.residual() == 0 && tr.ledger.used_ambulance_hour_unit >= 0;

    // Fixture POL_2 menurunkan er_crowding dibanding POL_0 pada input sama
    let sc2 = KairosScenario::decode(2);
    let mut ts0 = TriageState::new(30);
    let mut ts2 = TriageState::new(30);
    triage_and_treat_patients(&mut ts0, &sc0, 5, 8, 8, 1.0);
    triage_and_treat_patients(&mut ts2, &sc2, 5, 8, 8, 1.0);
    let div_ok = ts2.er_crowding_sum < ts0.er_crowding_sum && ts2.ledger.residual() == 0;

    // Fixture POL_3 menurunkan unnecessary_dispatch dan menaikkan under_triage
    let sc3 = KairosScenario::decode(3);
    let mut ds0 = DispatchState::new(15);
    let mut ds3 = DispatchState::new(15);
    answer_and_dispatch_calls(&mut ds0, &sc0, 5, 10, 20, 1.0, 1.0);
    answer_and_dispatch_calls(&mut ds3, &sc3, 5, 10, 20, 1.0, 1.0);
    let tri_ok = ds3.unnecessary_dispatch_sum < ds0.unnecessary_dispatch_sum
        && ds3.under_triage_sum > ds0.under_triage_sum
        && ds3.ledger.residual() == 0;

    p_ok && c_ok && a_ok && div_ok && tri_ok
}

pub fn audit_kairos_outcomes(outcomes: &[KairosOutcome]) -> (usize, usize, i64) {
    if outcomes.is_empty() {
        return (0, 0, 0);
    }

    let mut non_finite = 0usize;
    let mut max_res = 0i64;

    let vals_of = |r: &KairosOutcome| -> [f64; 13] {
        [
            r.treated_patient_unit as f64,
            r.left_without_treatment_unit as f64,
            r.dispatched_call_unit as f64,
            r.abandoned_call_unit as f64,
            r.critical_response_tick,
            r.low_acuity_wait_tick,
            r.er_crowding_unit,
            r.transport_time_tick,
            r.unnecessary_dispatch_unit,
            r.under_triage_unit,
            r.idle_lost_ambulance_hour_unit as f64,
            r.median_recovery_tick,
            r.pair_energy_sum,
        ]
    };

    let mut mins = vals_of(&outcomes[0]);
    let mut maxs = mins;

    for r in outcomes {
        max_res = max_res
            .max(r.patient_ledger_residual.abs())
            .max(r.call_ledger_residual.abs())
            .max(r.ambulance_ledger_residual.abs());
        let vs = vals_of(r);
        for (idx, &v) in vs.iter().enumerate() {
            if !v.is_finite() {
                non_finite += 1;
            }
            mins[idx] = mins[idx].min(v);
            maxs[idx] = maxs[idx].max(v);
        }
    }

    let mut const_cnt = 0usize;
    for idx in 0..mins.len() {
        if (maxs[idx] - mins[idx]).abs() < 1e-12 {
            const_cnt += 1;
        }
    }
    (const_cnt, non_finite, max_res)
}

pub fn check_route_hist(outcomes: &[KairosOutcome]) -> bool {
    let mut acc = [0u64; 6];
    for r in outcomes {
        for (k, slot) in acc.iter_mut().enumerate() {
            *slot += r.route_hist[k];
        }
    }
    acc.iter().all(|&c| c > 0)
}

pub fn validate_kairos_bounds(outcomes: &[KairosOutcome]) -> usize {
    let mut bad = 0usize;
    for r in outcomes {
        if r.treated_patient_unit < 0 || r.left_without_treatment_unit < 0 {
            bad += 1;
        }
        if r.dispatched_call_unit < 0 || r.abandoned_call_unit < 0 {
            bad += 1;
        }
        if r.critical_response_tick <= 0.0 || r.transport_time_tick <= 0.0 {
            bad += 1;
        }
        if r.er_crowding_unit < 0.0 || r.low_acuity_wait_tick <= 0.0 {
            bad += 1;
        }
        if r.median_recovery_tick < 0.0 || r.median_recovery_tick > 630.0 {
            bad += 1;
        }
    }
    bad
}

pub fn write_kairos_traces(
    out_dir: &Path,
    reg: &KairosRegistry,
    sentinel: &[KairosOutcome],
) -> std::io::Result<(usize, usize)> {
    let tdir = out_dir.join("traces");
    std::fs::create_dir_all(&tdir)?;

    let mut ref_w = BufWriter::new(File::create(tdir.join("trace_reference_summary.csv"))?);
    writeln!(ref_w, "tick,season,entity_from,entity_to,route_kind,event")?;
    let mut ref_rows = 0usize;
    for tick in 0..630usize {
        let a = tick % reg.entities.len();
        let mut b = (tick * 19 + 11) % reg.entities.len();
        if a == b {
            b = (b + 1) % reg.entities.len();
        }
        let rt = reg.route_between(a, b);
        writeln!(
            ref_w,
            "{},{},{},{},{},ems_tick",
            tick,
            tick / 210,
            reg.entities[a].code,
            reg.entities[b].code,
            rt.label()
        )?;
        ref_rows += 1;
    }
    ref_w.flush()?;

    let mut sent_w = BufWriter::new(File::create(tdir.join("trace_sentinel.csv"))?);
    writeln!(
        sent_w,
        "scenario_id,policy,disruption,treated,dispatched,crit_resp,low_wait,er_crowd,trans_time,unnec_disp,under_tri"
    )?;
    let mut sent_rows = 0usize;
    for r in sentinel {
        writeln!(
            sent_w,
            "{},{},{},{},{},{},{},{},{},{},{}",
            r.scenario_id,
            r.policy,
            r.disruption,
            r.treated_patient_unit,
            r.dispatched_call_unit,
            format_f6(r.critical_response_tick),
            format_f6(r.low_acuity_wait_tick),
            format_f6(r.er_crowding_unit),
            format_f6(r.transport_time_tick),
            format_f6(r.unnecessary_dispatch_unit),
            format_f6(r.under_triage_unit)
        )?;
        sent_rows += 1;
    }
    sent_w.flush()?;

    Ok((ref_rows, sent_rows))
}
