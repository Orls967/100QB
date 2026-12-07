use crate::assimilation::interpolate_and_assimilate_fields;
use crate::ecosystems::EcosystemBenchmark;
use crate::failure::fail_and_repair_sensors;
use crate::forecast::update_forecast_and_warning;
use crate::pairs::{evaluate_all_pairs, WorkerScratch};
use crate::registry::{Registry, NUM_CLUSTERS, NUM_ECOSYSTEMS, NUM_TIME_STEPS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{capacity_spec, crn_seed, decode_scenario};
use crate::sensing::collect_and_transmit_observations;

#[derive(Clone, Debug)]
pub struct TraceEntry {
    pub scenario_id: usize,
    pub tick: usize,
    pub eco_id: usize,
    pub pending_obs: i64,
    pub operational_sensors: i64,
    pub bandwidth_budget: i64,
    pub event_tag: &'static str,
}

#[derive(Clone, Debug)]
pub struct ScenarioRow {
    pub scenario_id: usize,
    pub disruption: usize,
    pub wx_regime: usize,
    pub sensor_regime: usize,
    pub cap_level: usize,
    pub rule: usize,
    pub policy: usize,
    pub assimilated_obs_unit: f64,
    pub rejected_obs_unit: f64,
    pub spurious_assimilated_obs_unit: f64,
    pub rejected_valid_extreme_unit: f64,
    pub forecast_error_unit: f64,
    pub forecast_delay_tick: f64,
    pub missed_event_unit: f64,
    pub sensor_downtime_tick: f64,
    pub coverage_ratio: f64,
    pub transmitted_bandwidth_unit: f64,
    pub warning_lead_tick: f64,
    pub median_recovery_tick: f64,
    pub pair_flux_index: f64,
    pub obs_residual: i64,
    pub sensor_residual: i64,
    pub bw_residual: i64,
    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
}

pub fn run_scenario(
    scenario_id: usize,
    reg: &Registry,
    eco_profiles: &[EcosystemBenchmark],
    scratch: &mut WorkerScratch,
    collect_trace: bool,
    placebo_zero_label: bool,
) -> (ScenarioRow, Vec<TraceEntry>) {
    let mut sc = decode_scenario(scenario_id);
    if placebo_zero_label {
        sc.policy = 0;
    }
    let cap = capacity_spec(sc.cap_level);
    let mut rng = Xoshiro256Pp::from_seed(crn_seed(sc.crn_base_id));

    let init_bw = cap.bw_per_tick / 2;
    scratch.net_state.reset(cap.init_sensors, init_bw);

    let init_pending: i64 = scratch.net_state.pending_obs.iter().sum();
    let init_op_sensors: i64 = scratch.net_state.operational_sensors.iter().sum();

    let mut collected_tot = 0i64;
    let mut assimilated_tot = 0i64;
    let mut rejected_tot = 0i64;

    let mut deployed_tot = 0i64;
    let mut repaired_tot = 0i64;
    let mut failed_tot = 0i64;
    let mut retired_tot = 0i64;

    let mut replenished_bw_tot = 0i64;
    let mut transmitted_bw_tot = 0i64;
    let mut dropped_bw_tot = 0i64;

    let mut spurious_assim_sum = 0i64;
    let mut rej_valid_ext_sum = 0i64;
    let mut missed_event_sum = 0i64;
    let mut downtime_sum = 0i64;
    let mut fc_err_sum = 0.0_f64;
    let mut fc_delay_sum = 0.0_f64;
    let mut cov_sum = 0.0_f64;
    let mut warn_lead_sum = 0.0_f64;

    let mut traces = if collect_trace {
        Vec::with_capacity(NUM_TIME_STEPS)
    } else {
        Vec::new()
    };

    for tick in 0..NUM_TIME_STEPS {
        let mut cluster_wx_shock = [1.0_f64; NUM_CLUSTERS];
        for c in &mut cluster_wx_shock {
            *c = rng.lognormal(0.0, 0.22);
        }

        let sens = collect_and_transmit_observations(
            tick,
            &sc,
            reg,
            eco_profiles,
            &cluster_wx_shock,
            &mut rng,
            &mut scratch.net_state,
        );
        let fail = fail_and_repair_sensors(
            tick,
            &sc,
            reg,
            eco_profiles,
            &cluster_wx_shock,
            &mut rng,
            &mut scratch.net_state,
        );
        let assim = interpolate_and_assimilate_fields(&sc, &sens, &mut scratch.net_state);
        let fc = update_forecast_and_warning(&sc, &sens, &assim);

        collected_tot += sens.collected_obs;
        assimilated_tot += assim.assimilated_obs;
        rejected_tot += assim.rejected_obs;

        deployed_tot += fail.deployed_sensors;
        repaired_tot += fail.repaired_sensors;
        failed_tot += fail.failed_sensors;
        retired_tot += fail.retired_sensors;

        replenished_bw_tot += sens.replenished_bw;
        transmitted_bw_tot += sens.transmitted_bw;
        dropped_bw_tot += sens.dropped_bw;

        spurious_assim_sum += assim.spurious_assimilated;
        rej_valid_ext_sum += assim.rejected_valid_extreme;
        missed_event_sum += sens.missed_event_obs;
        downtime_sum += fail.sensor_downtime_tick;
        fc_err_sum += fc.forecast_error_unit;
        fc_delay_sum += fc.forecast_delay_tick;
        cov_sum += assim.coverage_ratio;
        warn_lead_sum += fc.warning_lead_tick;

        if collect_trace {
            let tag = if fail.failed_sensors > 0 {
                "sensor_failure"
            } else if assim.rejected_obs > 0 {
                "qc_assimilation"
            } else {
                "obs_transmit"
            };
            let eid = tick % NUM_ECOSYSTEMS;
            traces.push(TraceEntry {
                scenario_id,
                tick,
                eco_id: eid,
                pending_obs: scratch.net_state.pending_obs[eid],
                operational_sensors: scratch.net_state.operational_sensors[eid],
                bandwidth_budget: scratch.net_state.bandwidth_budget[9],
                event_tag: tag,
            });
        }
    }

    let final_pending: i64 = scratch.net_state.pending_obs.iter().sum();
    let final_op_sensors: i64 = scratch.net_state.operational_sensors.iter().sum();
    let final_bw: i64 = scratch.net_state.bandwidth_budget.iter().sum();

    let obs_residual = (init_pending + collected_tot) - (assimilated_tot + rejected_tot + final_pending);
    let sensor_residual = (init_op_sensors + deployed_tot + repaired_tot)
        - (failed_tot + retired_tot + final_op_sensors);
    let bw_residual =
        (init_bw + replenished_bw_tot) - (transmitted_bw_tot + dropped_bw_tot + final_bw);

    let pairs_res = evaluate_all_pairs(&reg.entities, reg, scenario_id, scratch, None);
    let mean_rec = if scratch.net_state.recovery_events > 0 {
        (scratch.net_state.recovery_sum_ticks as f64)
            / (scratch.net_state.recovery_events as f64)
    } else {
        0.0
    };

    let row = ScenarioRow {
        scenario_id,
        disruption: sc.disruption,
        wx_regime: sc.wx_regime,
        sensor_regime: sc.sensor_regime,
        cap_level: sc.cap_level,
        rule: sc.rule,
        policy: decode_scenario(scenario_id).policy,
        assimilated_obs_unit: assimilated_tot as f64,
        rejected_obs_unit: rejected_tot as f64,
        spurious_assimilated_obs_unit: spurious_assim_sum as f64,
        rejected_valid_extreme_unit: rej_valid_ext_sum as f64,
        forecast_error_unit: fc_err_sum / (NUM_TIME_STEPS as f64),
        forecast_delay_tick: fc_delay_sum / (NUM_TIME_STEPS as f64),
        missed_event_unit: missed_event_sum as f64,
        sensor_downtime_tick: downtime_sum as f64,
        coverage_ratio: cov_sum / (NUM_TIME_STEPS as f64),
        transmitted_bandwidth_unit: transmitted_bw_tot as f64,
        warning_lead_tick: warn_lead_sum / (NUM_TIME_STEPS as f64),
        median_recovery_tick: mean_rec,
        pair_flux_index: pairs_res.total_flux_index,
        obs_residual,
        sensor_residual,
        bw_residual,
        observed_pairs: pairs_res.observed_pairs,
        missing_pairs: pairs_res.missing_pairs,
        self_pairs: pairs_res.self_pairs,
    };

    (row, traces)
}

pub fn run_parallel(
    scenario_ids: &[usize],
    workers: usize,
    reg: &Registry,
    eco_profiles: &[EcosystemBenchmark],
    collect_sentinel_traces: bool,
) -> (Vec<ScenarioRow>, Vec<TraceEntry>) {
    let n = scenario_ids.len();
    let w = workers.max(1).min(n.max(1));
    let chunk = n.div_ceil(w);

    let mut chunk_results: Vec<(Vec<ScenarioRow>, Vec<TraceEntry>)> = Vec::with_capacity(w);
    std::thread::scope(|scope| {
        let mut handles = Vec::with_capacity(w);
        for wi in 0..w {
            let start = wi * chunk;
            let end = ((wi + 1) * chunk).min(n);
            let slice = if start < end {
                &scenario_ids[start..end]
            } else {
                &[]
            };
            handles.push(scope.spawn(move || {
                let mut scratch = WorkerScratch::new();
                let mut rows = Vec::with_capacity(slice.len());
                let mut traces = Vec::new();
                for &sid in slice {
                    let want_tr = collect_sentinel_traces && decode_scenario(sid).is_sentinel;
                    let (row, tr) = run_scenario(sid, reg, eco_profiles, &mut scratch, want_tr, false);
                    rows.push(row);
                    if !tr.is_empty() {
                        traces.extend(tr);
                    }
                }
                (rows, traces)
            }));
        }
        for h in handles {
            chunk_results.push(h.join().expect("worker panicked"));
        }
    });

    let mut all_rows = Vec::with_capacity(n);
    let mut all_traces = Vec::new();
    for (rows, tr) in chunk_results {
        all_rows.extend(rows);
        all_traces.extend(tr);
    }
    (all_rows, all_traces)
}
