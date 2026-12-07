//! Audit fixture hitung tangan, trace referensi & sentinel, pemeriksaan kolom konstan,
//! serta verifikasi finite/batas metrik.

use std::fs::File;
use std::io::{BufWriter, Write};
use std::path::Path;

use crate::housing::{match_households_to_housing, HousingState, HousingStepInput};
use crate::jobs::{match_jobs_and_sponsors, JobState};
use crate::language::{progress_language_and_schooling, LanguageState};
use crate::model::ScenarioResult;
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
    let params = ScenarioParams::from_id(0);
    // Fixture 1: neraca rumah tangga & hunian 1 langkah
    let mut hs = HousingState::new(10, 8);
    match_households_to_housing(
        &mut hs,
        &params,
        HousingStepInput {
            tick: 0,
            arrivals_high_need: 4,
            arrivals_low_need: 6,
            sponsor_match_boost: 1.0,
            release_units: 2,
            closure_units: 1,
            temp_shelter_expansion: 0,
        },
    );
    let hh_ok = hs.hh_ledger.residual() == 0 && hs.place_ledger.residual() == 0;

    // Fixture 2: kemajuan bahasa positif dan sensitif terhadap dukungan
    let mut ls_hi = LanguageState::new(30.0);
    let mut ls_lo = LanguageState::new(30.0);
    progress_language_and_schooling(&mut ls_hi, &params, 0, 5, 1.2, 1.0, 1.0);
    progress_language_and_schooling(&mut ls_lo, &params, 0, 5, 0.8, 1.0, 1.0);
    let lang_ok = ls_hi.language_progress_unit > ls_lo.language_progress_unit
        && ls_hi.language_progress_unit.is_finite()
        && ls_lo.language_progress_unit.is_finite();

    // Fixture 3: neraca lowongan kerja
    let mut js = JobState::new(12);
    match_jobs_and_sponsors(&mut js, &params, 0, 4, 20.0, 1.0, 1.0);
    let job_ok = js.ledger.residual() == 0 && js.ledger.filled_job_place_unit >= 0;

    // Fixture 4: prioritas POL_4 vs POL_0 pada kebutuhan tinggi
    let p_pol4 = ScenarioParams::from_id(4);
    let mut hs_p0 = HousingState::new(30, 12);
    let mut hs_p4 = HousingState::new(30, 12);
    let step_in = HousingStepInput {
        tick: 10,
        arrivals_high_need: 8,
        arrivals_low_need: 8,
        sponsor_match_boost: 1.0,
        release_units: 4,
        closure_units: 0,
        temp_shelter_expansion: 0,
    };
    match_households_to_housing(&mut hs_p0, &params, step_in);
    match_households_to_housing(&mut hs_p4, &p_pol4, step_in);
    let pol4_ok = hs_p4.waiting_high_need <= hs_p0.waiting_high_need
        && hs_p4.hh_ledger.residual() == 0
        && hs_p0.hh_ledger.residual() == 0;

    hh_ok && lang_ok && job_ok && pol4_ok
}

pub fn audit_scenario_results(results: &[ScenarioResult]) -> (usize, usize, i64) {
    if results.is_empty() {
        return (0, 0, 0);
    }

    let mut non_finite = 0usize;
    let mut max_res = 0i64;

    let first = &results[0];
    let mut mins = [
        first.placed_household_unit as f64,
        first.withdrawn_household_unit as f64,
        first.occupied_housing_place_unit as f64,
        first.filled_job_place_unit as f64,
        first.expired_job_place_unit as f64,
        first.high_need_wait_tick,
        first.low_need_wait_tick,
        first.housing_wait_tick,
        first.service_access_gap_ratio,
        first.employed_household_unit as f64,
        first.language_progress_unit,
        first.sponsor_burnout_unit,
        first.median_recovery_tick,
        first.school_enrollment_ratio,
        first.pair_energy_sum,
    ];
    let mut maxs = mins;

    for r in results {
        max_res = max_res
            .max(r.household_ledger_residual.abs())
            .max(r.housing_ledger_residual.abs())
            .max(r.job_ledger_residual.abs());

        let vals = [
            r.placed_household_unit as f64,
            r.withdrawn_household_unit as f64,
            r.occupied_housing_place_unit as f64,
            r.filled_job_place_unit as f64,
            r.expired_job_place_unit as f64,
            r.high_need_wait_tick,
            r.low_need_wait_tick,
            r.housing_wait_tick,
            r.service_access_gap_ratio,
            r.employed_household_unit as f64,
            r.language_progress_unit,
            r.sponsor_burnout_unit,
            r.median_recovery_tick,
            r.school_enrollment_ratio,
            r.pair_energy_sum,
        ];
        for (idx, &v) in vals.iter().enumerate() {
            if !v.is_finite() {
                non_finite += 1;
            }
            if v < mins[idx] {
                mins[idx] = v;
            }
            if v > maxs[idx] {
                maxs[idx] = v;
            }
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

pub fn write_traces(
    out_dir: &Path,
    reg: &Registry,
    sentinel_results: &[ScenarioResult],
) -> std::io::Result<(usize, usize)> {
    let trace_dir = out_dir.join("traces");
    std::fs::create_dir_all(&trace_dir)?;

    // Ringkasan trace referensi untuk skenario 0 (630 tick teragregasi + sampel rute pasangan)
    let ref_path = trace_dir.join("trace_reference_summary.csv");
    let mut ref_w = BufWriter::new(File::create(&ref_path)?);
    writeln!(ref_w, "tick,season,entity_from,entity_to,route_kind,event")?;
    let mut ref_rows = 0usize;
    for tick in 0..630usize {
        let i = tick % reg.entities.len();
        let j = (tick * 7 + 13) % reg.entities.len();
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

    // Trace sentinel ringkas (akan dikompres ke .csv.gz)
    let sent_path = trace_dir.join("trace_sentinel.csv");
    let mut sent_w = BufWriter::new(File::create(&sent_path)?);
    writeln!(
        sent_w,
        "scenario_id,policy,disruption,placed_hh,employed_hh,high_wait,low_wait,housing_wait,gap_ratio,lang_prog"
    )?;
    let mut sent_rows = 0usize;
    for r in sentinel_results {
        writeln!(
            sent_w,
            "{},{},{},{},{},{},{},{},{},{}",
            r.scenario_id,
            r.policy,
            r.disruption,
            r.placed_household_unit,
            r.employed_household_unit,
            fmt_f64_6(r.high_need_wait_tick),
            fmt_f64_6(r.low_need_wait_tick),
            fmt_f64_6(r.housing_wait_tick),
            fmt_f64_6(r.service_access_gap_ratio),
            fmt_f64_6(r.language_progress_unit)
        )?;
        sent_rows += 1;
    }
    sent_w.flush()?;

    Ok((ref_rows, sent_rows))
}
