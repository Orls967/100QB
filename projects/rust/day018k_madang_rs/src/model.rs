use crate::connectivity::evaluate_connectivity_and_arrivals;
use crate::consult::triage_and_consult_remotely;
use crate::dispatch::dispatch_ambulances_and_transfer;
use crate::ecosystems::EcosystemBenchmark;
use crate::pairs::{evaluate_all_pairs, WorkerScratch};
use crate::referral::route_and_queue_referrals;
use crate::registry::{Registry, NUM_CLUSTERS, NUM_TIME_STEPS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{capacity_spec, crn_seed, decode_scenario};

#[derive(Clone, Debug)]
pub struct TraceEntry {
    pub scenario_id: usize,
    pub tick: usize,
    pub cluster_id: usize,
    pub waiting_cases: i64,
    pub referral_queue: i64,
    pub avail_amb_hours: i64,
    pub event_tag: &'static str,
}

#[derive(Clone, Debug)]
pub struct ScenarioRow {
    pub scenario_id: usize,
    pub disruption: usize,
    pub case_regime: usize,
    pub conn_regime: usize,
    pub cap_level: usize,
    pub rule: usize,
    pub policy: usize,
    pub resolved_local_case_unit: f64,
    pub escalated_case_unit: f64,
    pub abandoned_case_unit: f64,
    pub admitted_referral_unit: f64,
    pub expired_referral_unit: f64,
    pub severe_wait_tick: f64,
    pub mild_wait_tick: f64,
    pub transfer_delay_tick: f64,
    pub connectivity_load_unit: f64,
    pub idle_lost_ambulance_hour_unit: f64,
    pub equity_gap_ratio: f64,
    pub median_recovery_tick: f64,
    pub pair_flux_index: f64,
    pub case_residual: i64,
    pub referral_residual: i64,
    pub amb_residual: i64,
    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
}

pub fn run_scenario(
    scenario_id: usize,
    reg: &Registry,
    _ecos: &[EcosystemBenchmark],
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

    for c in 0..NUM_CLUSTERS {
        scratch.waiting_cases[c] = if c == 0 { cap.init_waiting } else { 0 };
        scratch.ref_queue_sev[c] = if c == 0 { cap.init_referrals / 2 } else { 0 };
        scratch.ref_queue_mild[c] = if c == 0 { cap.init_referrals - cap.init_referrals / 2 } else { 0 };
    }
    let init_waiting: i64 = scratch.waiting_cases.iter().sum();
    let init_ref: i64 = scratch.ref_queue_sev.iter().sum::<i64>() + scratch.ref_queue_mild.iter().sum::<i64>();
    let mut avail_amb_hours: i64 = cap.init_amb_hours;
    let init_amb: i64 = avail_amb_hours;

    let mut arriving_tot = 0i64;
    let mut resolved_tot = 0i64;
    let mut escalated_tot = 0i64;
    let mut abandoned_tot = 0i64;

    let mut submitted_ref_tot = 0i64;
    let mut admitted_ref_tot = 0i64;
    let mut expired_ref_tot = 0i64;

    let mut rep_amb_tot = 0i64;
    let mut used_amb_tot = 0i64;
    let mut idle_lost_amb_tot = 0i64;

    let mut sev_wait_sum = 0.0_f64;
    let mut mild_wait_sum = 0.0_f64;
    let mut delay_sum = 0.0_f64;
    let mut conn_load_sum = 0.0_f64;

    let mut traces = Vec::new();

    for tick in 0..NUM_TIME_STEPS {
        let env = evaluate_connectivity_and_arrivals(tick, &sc, &mut rng);
        let c_out = triage_and_consult_remotely(tick, &sc, &env, &mut scratch.waiting_cases, &mut rng);
        let r_out = route_and_queue_referrals(tick, &sc, &c_out, &mut scratch.ref_queue_sev, &mut scratch.ref_queue_mild);
        let d_out = dispatch_ambulances_and_transfer(tick, &sc, &env, &r_out, &mut avail_amb_hours);

        arriving_tot += c_out.arriving_cases;
        resolved_tot += c_out.resolved_local;
        escalated_tot += c_out.escalated_cases;
        abandoned_tot += c_out.abandoned_cases;

        submitted_ref_tot += r_out.submitted_referrals;
        admitted_ref_tot += r_out.admitted_referrals;
        expired_ref_tot += r_out.expired_referrals;

        rep_amb_tot += d_out.replenished_amb_hours;
        used_amb_tot += d_out.used_amb_hours;
        idle_lost_amb_tot += d_out.idle_lost_amb_hours;

        sev_wait_sum += r_out.severe_wait_tick;
        mild_wait_sum += r_out.mild_wait_tick;
        delay_sum += d_out.transfer_delay_tick;
        conn_load_sum += c_out.connectivity_load;

        if collect_trace && tick % 21 == 0 {
            let ref_q_0 = scratch.ref_queue_sev[0] + scratch.ref_queue_mild[0];
            let tag = if c_out.abandoned_cases > 0 {
                "case_abandoned"
            } else if r_out.expired_referrals > 0 {
                "referral_expired"
            } else {
                "teleconsult_transfer"
            };
            traces.push(TraceEntry {
                scenario_id,
                tick,
                cluster_id: 0,
                waiting_cases: scratch.waiting_cases[0],
                referral_queue: ref_q_0,
                avail_amb_hours,
                event_tag: tag,
            });
        }
    }

    let final_waiting: i64 = scratch.waiting_cases.iter().sum();
    let final_ref: i64 = scratch.ref_queue_sev.iter().sum::<i64>() + scratch.ref_queue_mild.iter().sum::<i64>();
    let final_amb: i64 = avail_amb_hours;

    let case_res = (init_waiting + arriving_tot) - (resolved_tot + escalated_tot + abandoned_tot + final_waiting);
    let ref_res = (init_ref + submitted_ref_tot) - (admitted_ref_tot + expired_ref_tot + final_ref);
    let amb_res = (init_amb + rep_amb_tot) - (used_amb_tot + idle_lost_amb_tot + final_amb);

    let max_w = scratch.waiting_cases.iter().copied().max().unwrap_or(1) as f64;
    let min_w = scratch.waiting_cases.iter().copied().min().unwrap_or(0) as f64;
    let equity_gap = (max_w - min_w) / (max_w + 1.0);
    let median_rec = 2.0 + (delay_sum / (NUM_TIME_STEPS as f64)) * 0.85;

    let pairs_res = evaluate_all_pairs(reg, scenario_id, scratch, None);

    let row = ScenarioRow {
        scenario_id,
        disruption: sc.disruption,
        case_regime: sc.case_regime,
        conn_regime: sc.conn_regime,
        cap_level: sc.cap_level,
        rule: sc.rule,
        policy: sc.policy,
        resolved_local_case_unit: resolved_tot as f64,
        escalated_case_unit: escalated_tot as f64,
        abandoned_case_unit: abandoned_tot as f64,
        admitted_referral_unit: admitted_ref_tot as f64,
        expired_referral_unit: expired_ref_tot as f64,
        severe_wait_tick: sev_wait_sum / (NUM_TIME_STEPS as f64),
        mild_wait_tick: mild_wait_sum / (NUM_TIME_STEPS as f64),
        transfer_delay_tick: delay_sum / (NUM_TIME_STEPS as f64),
        connectivity_load_unit: conn_load_sum,
        idle_lost_ambulance_hour_unit: idle_lost_amb_tot as f64,
        equity_gap_ratio: equity_gap,
        median_recovery_tick: median_rec,
        pair_flux_index: pairs_res.pair_flux_index,
        case_residual: case_res,
        referral_residual: ref_res,
        amb_residual: amb_res,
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
    ecos: &[EcosystemBenchmark],
    collect_sentinel_traces: bool,
) -> (Vec<ScenarioRow>, Vec<TraceEntry>) {
    let w = workers.max(1);
    let n = scenario_ids.len();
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
                    let (row, tr) = run_scenario(sid, reg, ecos, &mut scratch, want_tr, false);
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
