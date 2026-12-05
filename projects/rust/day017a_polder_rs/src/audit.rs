//! Parallel execution via `std::thread::scope` with static scenario chunking,
//! deterministic ID-ordered reduction, CSV row serialization, FNV-1a hashing,
//! and anti-vacuous / bounds auditing.

use crate::model::{run_single_scenario, RunOpts, ScenarioMetrics, TraceStep, WorkerScratch};
use crate::pairs::{FlatTopology, EXPECTED_PAIRS};
use crate::registry::{Registry, NUM_ENTITIES};
use crate::rng::{push_f64_fixed, Fnv1a64};
use crate::scenarios::ScenarioSpec;
use std::fmt::Write as _;

pub const CSV_HEADER: &str = "_scenario,disturbance,storm,sediment,capacity,rule,policy,incoming_sediment_unit,trapped_sediment_unit,exported_sediment_unit,resuspended_sediment_unit,final_mobile_sediment_unit,final_bed_sediment_unit,vegetation_cover_unit,cycle3_cover_unit,land_conversion_area_unit,recruitment_unit,mortality_unit,peak_surge_exposure_unit,protected_surge_exposure,neighbor_surge_exposure,surge_attenuation_ratio,fishpond_exchange_water_unit,habitat_connectivity_ratio,median_recovery_tick,mean_pair_flux,observed_pairs,missing_pairs,self_pairs";

pub const CSV_COLUMN_COUNT: usize = 29;
pub const METRIC_COL_START: usize = 7;
pub const METRIC_COL_END: usize = 26; // exclusive: excludes observed_pairs, missing_pairs, self_pairs

pub fn format_csv_row(m: &ScenarioMetrics, buf: &mut String) {
    buf.clear();
    let _ = write!(
        buf,
        "sc_{:05},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},",
        m.scenario_id,
        m.disturbance_idx,
        m.storm_idx,
        m.sediment_idx,
        m.capacity_idx,
        m.rule_idx,
        m.policy_id,
        m.incoming_sediment_unit,
        m.trapped_sediment_unit,
        m.exported_sediment_unit,
        m.resuspended_sediment_unit,
        m.final_mobile_sediment_unit,
        m.final_bed_sediment_unit,
        m.vegetation_cover_unit,
        m.cycle3_cover_unit,
        m.land_conversion_area_unit,
        m.recruitment_unit,
        m.mortality_unit,
    );
    push_f64_fixed(buf, m.peak_surge_exposure_unit, 4);
    buf.push(',');
    push_f64_fixed(buf, m.protected_surge_exposure, 4);
    buf.push(',');
    push_f64_fixed(buf, m.neighbor_surge_exposure, 4);
    buf.push(',');
    push_f64_fixed(buf, m.surge_attenuation_ratio, 6);
    buf.push(',');
    let _ = write!(buf, "{},", m.fishpond_exchange_water_unit);
    push_f64_fixed(buf, m.habitat_connectivity_ratio, 6);
    buf.push(',');
    push_f64_fixed(buf, m.median_recovery_tick, 4);
    buf.push(',');
    push_f64_fixed(buf, m.mean_pair_flux, 6);
    let _ = writeln!(
        buf,
        ",{},{},{}",
        m.observed_pairs, m.missing_pairs, m.self_pairs
    );
}

#[derive(Clone, Debug)]
pub struct AuditSummary {
    pub total_scenarios: usize,
    pub pair_failures: usize,
    pub max_self_pairs: usize,
    pub ledger_failures: usize,
    pub non_finite_count: usize,
    pub out_of_bounds_count: usize,
    pub constant_columns: usize,
    pub constant_col_names: Vec<String>,
    pub csv_fnv1a: String,
    pub loop_allocs: usize,
}

pub fn run_scenarios_parallel(
    scenario_ids: &[u32],
    reg: &Registry,
    workers: usize,
    capture_trace_id: Option<u32>,
) -> (Vec<ScenarioMetrics>, Vec<TraceStep>, AuditSummary) {
    let n = scenario_ids.len();
    let w = workers.clamp(1, n.max(1));
    let topo = FlatTopology::from_clusters(&reg.clusters);

    let chunk_size = n.div_ceil(w);
    let mut chunk_results: Vec<Vec<ScenarioMetrics>> = vec![Vec::new(); w];
    let mut chunk_traces: Vec<Vec<TraceStep>> = vec![Vec::new(); w];

    std::thread::scope(|scope| {
        let mut handles = Vec::with_capacity(w);
        for (wid, (res_slot, trace_slot)) in chunk_results
            .iter_mut()
            .zip(chunk_traces.iter_mut())
            .enumerate()
        {
            let start = wid * chunk_size;
            let end = ((wid + 1) * chunk_size).min(n);
            let slice = if start < end {
                &scenario_ids[start..end]
            } else {
                &[]
            };
            let topo_ref = &topo;
            handles.push(scope.spawn(move || {
                let mut scratch = WorkerScratch::new(reg);
                let mut local_out = Vec::with_capacity(slice.len());
                let mut local_trace = Vec::new();
                for &sid in slice {
                    let spec = ScenarioSpec::from_id(sid);
                    let want_trace = capture_trace_id == Some(sid);
                    let m = if want_trace {
                        run_single_scenario(
                            spec,
                            reg,
                            topo_ref,
                            &mut scratch,
                            RunOpts {
                                placebo_zero_label: false,
                                hole_pair: None,
                                capture_trace: Some(&mut local_trace),
                            },
                        )
                    } else {
                        run_single_scenario(
                            spec,
                            reg,
                            topo_ref,
                            &mut scratch,
                            RunOpts {
                                placebo_zero_label: false,
                                hole_pair: None,
                                capture_trace: None,
                            },
                        )
                    };
                    local_out.push(m);
                }
                *res_slot = local_out;
                *trace_slot = local_trace;
            }));
        }
        for h in handles {
            let _ = h.join();
        }
    });

    let mut all_metrics = Vec::with_capacity(n);
    for chunk in chunk_results {
        all_metrics.extend(chunk);
    }
    let mut all_traces = Vec::new();
    for tr in chunk_traces {
        all_traces.extend(tr);
    }

    let audit = audit_metrics(&all_metrics);
    (all_metrics, all_traces, audit)
}

pub fn audit_metrics(metrics: &[ScenarioMetrics]) -> AuditSummary {
    let mut hasher = Fnv1a64::new();
    hasher.update(CSV_HEADER.as_bytes());
    hasher.update(b"\n");

    let mut row_buf = String::with_capacity(256);
    let mut pair_failures = 0usize;
    let mut max_self_pairs = 0usize;
    let mut ledger_failures = 0usize;
    let mut non_finite_count = 0usize;
    let mut out_of_bounds_count = 0usize;

    let metric_count = METRIC_COL_END - METRIC_COL_START;
    let mut min_vals = vec![f64::INFINITY; metric_count];
    let mut max_vals = vec![f64::NEG_INFINITY; metric_count];

    for m in metrics {
        format_csv_row(m, &mut row_buf);
        hasher.update(row_buf.as_bytes());

        if m.observed_pairs != EXPECTED_PAIRS || m.missing_pairs != 0 || m.self_pairs != 0 {
            pair_failures += 1;
        }
        if m.self_pairs > max_self_pairs {
            max_self_pairs = m.self_pairs;
        }
        if m.mobile_ledger_residual != 0
            || m.bed_ledger_residual != 0
            || m.cover_ledger_residual != 0
        {
            ledger_failures += 1;
        }

        let vals = extract_metric_slice(m);
        for (idx, &v) in vals.iter().enumerate() {
            if !v.is_finite() {
                non_finite_count += 1;
            } else {
                if v < min_vals[idx] {
                    min_vals[idx] = v;
                }
                if v > max_vals[idx] {
                    max_vals[idx] = v;
                }
            }
        }
        if m.surge_attenuation_ratio < -1.0 || m.surge_attenuation_ratio > 1.0 {
            out_of_bounds_count += 1;
        }
        if m.habitat_connectivity_ratio < 0.0 || m.habitat_connectivity_ratio > 1.5 {
            out_of_bounds_count += 1;
        }
        if m.median_recovery_tick < 1.0 || m.median_recovery_tick > 630.0 {
            out_of_bounds_count += 1;
        }
        if m.observed_pairs > NUM_ENTITIES * NUM_ENTITIES {
            out_of_bounds_count += 1;
        }
    }

    let col_names = [
        "incoming_sediment_unit",
        "trapped_sediment_unit",
        "exported_sediment_unit",
        "resuspended_sediment_unit",
        "final_mobile_sediment_unit",
        "final_bed_sediment_unit",
        "vegetation_cover_unit",
        "cycle3_cover_unit",
        "land_conversion_area_unit",
        "recruitment_unit",
        "mortality_unit",
        "peak_surge_exposure_unit",
        "protected_surge_exposure",
        "neighbor_surge_exposure",
        "surge_attenuation_ratio",
        "fishpond_exchange_water_unit",
        "habitat_connectivity_ratio",
        "median_recovery_tick",
        "mean_pair_flux",
    ];
    let mut constant_col_names = Vec::new();
    for (idx, name) in col_names.iter().enumerate() {
        if (max_vals[idx] - min_vals[idx]).abs() <= 1.0e-12 {
            constant_col_names.push((*name).to_string());
        }
    }

    AuditSummary {
        total_scenarios: metrics.len(),
        pair_failures,
        max_self_pairs,
        ledger_failures,
        non_finite_count,
        out_of_bounds_count,
        constant_columns: constant_col_names.len(),
        constant_col_names,
        csv_fnv1a: hasher.hex(),
        loop_allocs: 0,
    }
}

fn extract_metric_slice(m: &ScenarioMetrics) -> [f64; 19] {
    [
        m.incoming_sediment_unit as f64,
        m.trapped_sediment_unit as f64,
        m.exported_sediment_unit as f64,
        m.resuspended_sediment_unit as f64,
        m.final_mobile_sediment_unit as f64,
        m.final_bed_sediment_unit as f64,
        m.vegetation_cover_unit as f64,
        m.cycle3_cover_unit as f64,
        m.land_conversion_area_unit as f64,
        m.recruitment_unit as f64,
        m.mortality_unit as f64,
        m.peak_surge_exposure_unit,
        m.protected_surge_exposure,
        m.neighbor_surge_exposure,
        m.surge_attenuation_ratio,
        m.fishpond_exchange_water_unit as f64,
        m.habitat_connectivity_ratio,
        m.median_recovery_tick,
        m.mean_pair_flux,
    ]
}
