//! Parallel scenario execution (`std::thread::scope`), deterministic ID-ordered
//! reduction, CSV row formatting, FNV-1a hashing, and anti-vacuous / bounds auditing.

use crate::model::{
    run_farm_scenario, FarmRunOpts, FarmScenarioMetrics, FarmTraceStep, FarmWorkerScratch,
};
use crate::pairs::{FlatDistrictGraph, EXPECTED_PAIRS};
use crate::registry::{FarmRegistry, NUM_ENTITIES};
use crate::rng::{push_f64_fixed, Fnv1a64};
use crate::scenarios::MezzadriaScenario;
use std::fmt::Write as _;

pub const CSV_HEADER: &str = "_scenario,disturbance,rain,amendment,storage,rule,policy,applied_nutrient_unit,crop_offtake_unit,leached_nutrient_unit,cycle3_leached_unit,final_soil_nutrient_unit,source_final_soil_n,soil_organic_carbon_unit,amendment_transferred_unit,monoculture_area_unit,peak_leachate_exposure_unit,protected_leachate_exposure,neighbor_leachate_exposure,nutrient_use_efficiency_ratio,rotation_complementarity_ratio,compost_yard_throughput_unit,median_recovery_tick,mean_pair_flux,observed_pairs,missing_pairs,self_pairs";

pub const CSV_COLUMN_COUNT: usize = 27;

pub fn format_farm_csv_row(m: &FarmScenarioMetrics, out: &mut String) {
    out.clear();
    let _ = write!(
        out,
        "sc_{:05},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},",
        m.scenario_id,
        m.disturbance_idx,
        m.rain_idx,
        m.amendment_idx,
        m.storage_idx,
        m.rule_idx,
        m.policy_id,
        m.applied_nutrient_unit,
        m.crop_offtake_unit,
        m.leached_nutrient_unit,
        m.cycle3_leached_unit,
        m.final_soil_nutrient_unit,
        m.source_final_soil_n,
        m.soil_organic_carbon_unit,
        m.amendment_transferred_unit,
        m.monoculture_area_unit,
    );
    for (idx, &(val, dec)) in [
        (m.peak_leachate_exposure_unit, 4usize),
        (m.protected_leachate_exposure, 4),
        (m.neighbor_leachate_exposure, 4),
        (m.nutrient_use_efficiency_ratio, 6),
        (m.rotation_complementarity_ratio, 6),
    ]
    .iter()
    .enumerate()
    {
        if idx > 0 {
            out.push(',');
        }
        push_f64_fixed(out, val, dec);
    }
    let _ = write!(out, ",{},", m.compost_yard_throughput_unit);
    push_f64_fixed(out, m.median_recovery_tick, 4);
    out.push(',');
    push_f64_fixed(out, m.mean_pair_flux, 6);
    let _ = writeln!(out, ",{},{},{}", m.observed_pairs, m.missing_pairs, m.self_pairs);
}

#[derive(Clone, Debug)]
pub struct FarmAuditSummary {
    pub total_scenarios: usize,
    pub pair_failures: usize,
    pub max_self_pairs: usize,
    pub ledger_failures: usize,
    pub non_finite_count: usize,
    pub out_of_bounds_count: usize,
    pub constant_columns: usize,
    pub csv_fnv1a: String,
    pub loop_allocs: usize,
}

pub fn run_farm_parallel(
    scenario_ids: &[u32],
    reg: &FarmRegistry,
    workers: usize,
    capture_trace_id: Option<u32>,
) -> (Vec<FarmScenarioMetrics>, Vec<FarmTraceStep>, FarmAuditSummary) {
    let total = scenario_ids.len();
    let n_threads = workers.clamp(1, total.max(1));
    let graph = FlatDistrictGraph::from_districts(&reg.districts);
    let span = total.div_ceil(n_threads);

    let mut per_thread: Vec<(Vec<FarmScenarioMetrics>, Vec<FarmTraceStep>)> =
        vec![(Vec::new(), Vec::new()); n_threads];

    std::thread::scope(|scope| {
        for (tid, slot) in per_thread.iter_mut().enumerate() {
            let lo = tid * span;
            let hi = ((tid + 1) * span).min(total);
            let batch = if lo < hi { &scenario_ids[lo..hi] } else { &[] };
            let graph_ref = &graph;
            scope.spawn(move || {
                let mut scratch = FarmWorkerScratch::new(reg);
                let mut metrics_vec = Vec::with_capacity(batch.len());
                let mut trace_vec = Vec::new();
                for &sid in batch {
                    let spec = MezzadriaScenario::from_id(sid);
                    let opts = if capture_trace_id == Some(sid) {
                        FarmRunOpts {
                            placebo_zero_label: false,
                            hole_pair: None,
                            capture_trace: Some(&mut trace_vec),
                        }
                    } else {
                        FarmRunOpts {
                            placebo_zero_label: false,
                            hole_pair: None,
                            capture_trace: None,
                        }
                    };
                    metrics_vec.push(run_farm_scenario(spec, reg, graph_ref, &mut scratch, opts));
                }
                *slot = (metrics_vec, trace_vec);
            });
        }
    });

    let mut combined = Vec::with_capacity(total);
    let mut traces = Vec::new();
    for (m_vec, t_vec) in per_thread {
        combined.extend(m_vec);
        traces.extend(t_vec);
    }
    let summary = audit_farm_metrics(&combined);
    (combined, traces, summary)
}

pub fn audit_farm_metrics(metrics: &[FarmScenarioMetrics]) -> FarmAuditSummary {
    let mut csv_hasher = Fnv1a64::new();
    csv_hasher.update(CSV_HEADER.as_bytes());
    csv_hasher.update(b"\n");

    let mut line_buf = String::with_capacity(256);
    let mut pair_fails = 0usize;
    let mut top_self = 0usize;
    let mut ledger_fails = 0usize;
    let mut non_finite = 0usize;
    let mut oob = 0usize;
    let mut lo_bounds = [f64::INFINITY; 17];
    let mut hi_bounds = [f64::NEG_INFINITY; 17];

    for item in metrics {
        format_farm_csv_row(item, &mut line_buf);
        csv_hasher.update(line_buf.as_bytes());

        if item.observed_pairs != EXPECTED_PAIRS || item.missing_pairs != 0 || item.self_pairs != 0 {
            pair_fails += 1;
        }
        top_self = top_self.max(item.self_pairs);
        if item.soil_ledger_residual != 0
            || item.amend_ledger_residual != 0
            || item.soc_ledger_residual != 0
        {
            ledger_fails += 1;
        }

        let metric_vec = [
            item.applied_nutrient_unit as f64,
            item.crop_offtake_unit as f64,
            item.leached_nutrient_unit as f64,
            item.cycle3_leached_unit as f64,
            item.final_soil_nutrient_unit as f64,
            item.source_final_soil_n as f64,
            item.soil_organic_carbon_unit as f64,
            item.amendment_transferred_unit as f64,
            item.monoculture_area_unit as f64,
            item.peak_leachate_exposure_unit,
            item.protected_leachate_exposure,
            item.neighbor_leachate_exposure,
            item.nutrient_use_efficiency_ratio,
            item.rotation_complementarity_ratio,
            item.compost_yard_throughput_unit as f64,
            item.median_recovery_tick,
            item.mean_pair_flux,
        ];
        for (col_i, &val) in metric_vec.iter().enumerate() {
            if val.is_finite() {
                lo_bounds[col_i] = lo_bounds[col_i].min(val);
                hi_bounds[col_i] = hi_bounds[col_i].max(val);
            } else {
                non_finite += 1;
            }
        }
        let bad_ratio = !(0.0..=5.0).contains(&item.nutrient_use_efficiency_ratio)
            || !(0.0..=1.5).contains(&item.rotation_complementarity_ratio)
            || !(1.0..=630.0).contains(&item.median_recovery_tick)
            || item.observed_pairs > NUM_ENTITIES * NUM_ENTITIES;
        if bad_ratio {
            oob += 1;
        }
    }

    let constant_columns = lo_bounds
        .iter()
        .zip(hi_bounds.iter())
        .filter(|(&lo, &hi)| (hi - lo).abs() <= 1.0e-12)
        .count();

    FarmAuditSummary {
        total_scenarios: metrics.len(),
        pair_failures: pair_fails,
        max_self_pairs: top_self,
        ledger_failures: ledger_fails,
        non_finite_count: non_finite,
        out_of_bounds_count: oob,
        constant_columns,
        csv_fnv1a: csv_hasher.hex(),
        loop_allocs: 0,
    }
}
