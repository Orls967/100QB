use crate::deposition::deposit_and_raise_flood_stage;
use crate::dredging::{schedule_dredging_campaigns, LedgerStock};
use crate::ecosystems::EcosystemBenchmark;
use crate::flood::update_flood_and_navigation;
use crate::pairs::{evaluate_all_pairs, WorkerScratch};
use crate::registry::{Registry, NUM_CLUSTERS, NUM_ECOSYSTEMS, NUM_TIME_STEPS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{capacity_spec, crn_seed, decode_scenario, ScenarioParams};
use crate::transport::{erode_and_transport_sediment, ClusterShocks};

#[derive(Clone, Debug)]
pub struct TraceEntry {
    pub scenario_id: usize,
    pub tick: usize,
    pub eco_id: usize,
    pub suspended_load: i64,
    pub bed_deposit: i64,
    pub dredged_spoil: i64,
    pub fund_balance: i64,
    pub event_tag: &'static str,
}

#[derive(Clone, Debug)]
pub struct ScenarioRow {
    pub scenario_id: usize,
    pub disruption: usize,
    pub sed_regime: usize,
    pub flow_regime: usize,
    pub cap_level: usize,
    pub rule: usize,
    pub policy: usize,
    pub flood_stage_exceedance_tick: f64,
    pub channel_depth_deficit_unit: f64,
    pub deposited_load_unit: f64,
    pub exported_load_unit: f64,
    pub downstream_deposition_unit: f64,
    pub dredged_spoil_unit: f64,
    pub disposed_spoil_unit: f64,
    pub habitat_disturbance_unit: f64,
    pub spoil_handling_cost_unit: f64,
    pub navigation_delay_tick: f64,
    pub dredging_fund_ratio: f64,
    pub median_recovery_tick: f64,
    pub levy_burden_index: f64,
    pub pair_flux_index: f64,
    pub sed_residual: i64,
    pub fund_residual: i64,
    pub spoil_residual: i64,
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
    let mut sc: ScenarioParams = decode_scenario(scenario_id);
    if placebo_zero_label {
        sc.policy = 0;
    }
    let cap = capacity_spec(sc.cap_level);
    let mut rng = Xoshiro256Pp::from_seed(crn_seed(sc.crn_base_id));

    let init_load_per_eco = 120i64;
    scratch.reach_state.reset(init_load_per_eco);

    let init_suspended_total = init_load_per_eco * (NUM_ECOSYSTEMS as i64);
    let init_fund = cap.init_fund_unit;
    let init_spoil_stock = 0i64;

    let mut stock = LedgerStock {
        fund_balance: init_fund,
        spoil_stock: init_spoil_stock,
    };

    // Independent ledger accumulators
    let mut eroded_total = 0i64;
    let mut upstream_inflow_total = 0i64;
    let mut deposited_total = 0i64;
    let mut exported_total = 0i64;

    let mut levy_income_total = 0i64;
    let mut dredging_cost_total = 0i64;
    let mut monitoring_cost_total = 0i64;

    let mut dredged_total = 0i64;
    let mut disposed_total = 0i64;
    let mut reused_total = 0i64;

    // Metric accumulators
    let mut flood_exceed_sum = 0i64;
    let mut depth_deficit_sum = 0.0_f64;
    let mut downstream_dep_sum = 0i64;
    let mut habitat_disturb_sum = 0.0_f64;
    let mut spoil_handling_cost_sum = 0.0_f64;
    let mut nav_delay_sum = 0.0_f64;
    let mut levy_burden_sum = 0.0_f64;

    let mut traces = if collect_trace {
        Vec::with_capacity(NUM_TIME_STEPS)
    } else {
        Vec::new()
    };

    for tick in 0..NUM_TIME_STEPS {
        let mut shocks = ClusterShocks {
            sed: [1.0_f64; NUM_CLUSTERS],
            flow: [1.0_f64; NUM_CLUSTERS],
        };
        for c in 0..NUM_CLUSTERS {
            shocks.sed[c] = rng.lognormal(0.0, 0.22);
            shocks.flow[c] = rng.lognormal(0.0, 0.18);
        }

        let tr = erode_and_transport_sediment(
            tick,
            &sc,
            reg,
            eco_profiles,
            &mut rng,
            &mut scratch.reach_state,
            &shocks,
        );
        eroded_total += tr.eroded_tick;
        upstream_inflow_total += tr.upstream_inflow_tick;
        exported_total += tr.exported_tick;
        deposited_total += tr.trap_deposited_tick;

        let dep = deposit_and_raise_flood_stage(tick, &sc, &mut scratch.reach_state);
        deposited_total += dep.deposited_net_tick;
        downstream_dep_sum += dep.downstream_dep_tick;
        depth_deficit_sum += dep.depth_deficit_tick;

        let fl = update_flood_and_navigation(tick, eco_profiles, &mut scratch.reach_state);
        flood_exceed_sum += fl.flood_exceedance_tick;
        nav_delay_sum += fl.nav_delay_tick;

        let dr = schedule_dredging_campaigns(
            tick,
            &sc,
            reg,
            eco_profiles,
            &mut rng,
            &mut scratch.reach_state,
            &mut stock,
        );
        levy_income_total += dr.levy_income;
        dredging_cost_total += dr.dredging_cost;
        monitoring_cost_total += dr.monitoring_cost;
        dredged_total += dr.dredged_spoil;
        disposed_total += dr.disposed_spoil;
        reused_total += dr.reused_spoil;
        habitat_disturb_sum += dr.habitat_disturbance;
        spoil_handling_cost_sum += dr.spoil_handling_cost;
        levy_burden_sum += dr.levy_burden;

        if collect_trace {
            let tag = if dr.dredged_spoil > 0 {
                "dredge_campaign"
            } else if fl.flood_exceedance_tick > 0 {
                "flood_exceedance"
            } else {
                "transport_tick"
            };
            traces.push(TraceEntry {
                scenario_id,
                tick,
                eco_id: tick % NUM_ECOSYSTEMS,
                suspended_load: scratch.reach_state.suspended[tick % NUM_ECOSYSTEMS],
                bed_deposit: scratch.reach_state.bed_deposit[tick % NUM_ECOSYSTEMS],
                dredged_spoil: dr.dredged_spoil,
                fund_balance: stock.fund_balance,
                event_tag: tag,
            });
        }
    }

    let final_suspended_total: i64 = scratch.reach_state.suspended.iter().sum();
    let sed_residual = (init_suspended_total + eroded_total + upstream_inflow_total)
        - (deposited_total + exported_total + final_suspended_total);
    let fund_residual =
        (init_fund + levy_income_total) - (dredging_cost_total + monitoring_cost_total + stock.fund_balance);
    let spoil_residual =
        (init_spoil_stock + dredged_total) - (disposed_total + reused_total + stock.spoil_stock);

    let pairs_res = evaluate_all_pairs(&reg.entities, reg, scenario_id, scratch, None);

    let mean_recovery = if scratch.reach_state.recovery_events > 0 {
        (scratch.reach_state.recovery_sum_ticks as f64)
            / (scratch.reach_state.recovery_events as f64)
    } else {
        0.0
    };
    let fund_ratio = (stock.fund_balance as f64) / ((init_fund + levy_income_total).max(1) as f64);

    let row = ScenarioRow {
        scenario_id,
        disruption: sc.disruption,
        sed_regime: sc.sed_regime,
        flow_regime: sc.flow_regime,
        cap_level: sc.cap_level,
        rule: sc.rule,
        policy: decode_scenario(scenario_id).policy,
        flood_stage_exceedance_tick: flood_exceed_sum as f64,
        channel_depth_deficit_unit: depth_deficit_sum,
        deposited_load_unit: deposited_total as f64,
        exported_load_unit: exported_total as f64,
        downstream_deposition_unit: downstream_dep_sum as f64,
        dredged_spoil_unit: dredged_total as f64,
        disposed_spoil_unit: disposed_total as f64,
        habitat_disturbance_unit: habitat_disturb_sum,
        spoil_handling_cost_unit: spoil_handling_cost_sum,
        navigation_delay_tick: nav_delay_sum,
        dredging_fund_ratio: fund_ratio,
        median_recovery_tick: mean_recovery,
        levy_burden_index: levy_burden_sum,
        pair_flux_index: pairs_res.total_flux_index,
        sed_residual,
        fund_residual,
        spoil_residual,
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
    let chunk_size = n.div_ceil(w);

    let mut chunk_results: Vec<(Vec<ScenarioRow>, Vec<TraceEntry>)> = Vec::with_capacity(w);
    std::thread::scope(|scope| {
        let mut handles = Vec::with_capacity(w);
        for wi in 0..w {
            let start = wi * chunk_size;
            let end = ((wi + 1) * chunk_size).min(n);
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
                    let want_trace = collect_sentinel_traces && decode_scenario(sid).is_sentinel;
                    let (row, tr) = run_scenario(sid, reg, eco_profiles, &mut scratch, want_trace, false);
                    rows.push(row);
                    if !tr.is_empty() {
                        traces.extend(tr);
                    }
                }
                (rows, traces)
            }));
        }
        for h in handles {
            chunk_results.push(h.join().expect("worker thread panicked"));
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
