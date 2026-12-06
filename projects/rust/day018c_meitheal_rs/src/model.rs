use crate::expiry::age_and_expire_stock;
use crate::ordering::{
    execute_inter_store_transfers, place_replenishment_orders, OrderLedger, OrderStepCtx,
    PendingOrder,
};
use crate::pairs::{evaluate_all_pairs, WorkerScratch};
use crate::registry::{EcoTier, Registry, NUM_ECOSYSTEMS, NUM_SUPPLY_CLUSTERS, NUM_TIME_STEPS};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::ScenarioSpec;
use crate::stock::{generate_rx_arrivals, EcoMedState, PolicyId};
use crate::supply::propagate_supplier_disruption;

#[derive(Clone, Debug)]
pub struct ScenarioResult {
    pub scenario_id: usize,
    pub code: String,
    pub disruption: usize,
    pub demand: usize,
    pub supply: usize,
    pub cap_level: usize,
    pub rule: usize,
    pub policy: usize,

    pub filled_prescription_unit: i64,
    pub unfilled_prescription_unit: i64,
    pub expired_stock_unit: i64,
    pub stockout_tick: i64,
    pub shortage_duration_tick: i64,
    pub emergency_premium_credit_unit: i64,
    pub order_lead_time_tick: f64,
    pub buffer_stock_utilization_ratio: f64,
    pub supplier_dependence_ratio: f64,
    pub transfer_handling_unit: i64,
    pub fill_rate_equity_gap_ratio: f64,
    pub median_recovery_tick: f64,
    pub pair_interaction_score: f64,

    // Split recipient/donor metrics for H3_POL4_TransferDepletion
    pub recipient_unfilled_rx: i64,
    pub donor_stockout_ticks: i64,

    pub stock_residual: i64,
    pub rx_residual: i64,
    pub order_residual: i64,

    pub observed_pairs: usize,
    pub missing_pairs: usize,
    pub self_pairs: usize,
}

#[derive(Clone, Debug)]
pub struct TraceEntry {
    pub scenario_code: String,
    pub tick: usize,
    pub event: String,
    pub filled_rx: i64,
    pub unfilled_rx: i64,
    pub expired_stock: i64,
    pub total_stock: i64,
}

pub fn run_scenario(
    reg: &Registry,
    ws: &mut WorkerScratch,
    sc: &ScenarioSpec,
    placebo_zero_label: bool,
    mut trace_out: Option<&mut Vec<TraceEntry>>,
) -> ScenarioResult {
    let active_pol = if placebo_zero_label {
        PolicyId::Pol0Control
    } else {
        sc.policy
    };

    let mut g = Xoshiro256Pp::new(sc.crn_seed);
    let mut states: Vec<EcoMedState> = (0..NUM_ECOSYSTEMS)
        .map(|e| {
            let eco = &reg.ecosystems[e];
            EcoMedState::new(
                &mut g,
                e,
                eco.cluster_id,
                eco.base_capacity,
                eco.base_shelf_life,
                sc.cap_level,
                active_pol,
            )
        })
        .collect();

    let mut pending = [PendingOrder::default(); 32];
    let mut order_ledger = OrderLedger::default();
    let mut supplier_halted = [false; NUM_SUPPLY_CLUSTERS];

    let mut recovery_ticks = [0i64; 32];
    let mut recovery_len = 0usize;
    let mut in_shortage = false;
    let mut shortage_start = 0usize;
    let mut total_shortage_ticks = 0i64;
    let mut halted_cluster_ticks = 0i64;

    let fefo = active_pol == PolicyId::Pol5FefoRedistribution;

    for tick in 0..NUM_TIME_STEPS {
        let quota_scale = propagate_supplier_disruption(
            &mut g,
            tick,
            sc.supply,
            sc.disruption,
            &mut supplier_halted,
        );
        halted_cluster_ticks += supplier_halted.iter().filter(|&&h| h).count() as i64;

        let order_ctx = OrderStepCtx {
            tick,
            total_ticks: NUM_TIME_STEPS,
            cap_lvl: sc.cap_level,
            rule: sc.rule,
            disruption: sc.disruption,
            pol: active_pol,
            supplier_halted: &supplier_halted,
            quota_scale,
        };
        place_replenishment_orders(
            &mut g,
            reg,
            &mut states,
            &mut pending,
            &mut order_ledger,
            &order_ctx,
        );

        execute_inter_store_transfers(reg, &mut states, active_pol);

        let mut filled_this_tick = 0i64;
        let mut unfilled_this_tick = 0i64;
        let mut expired_this_tick = 0i64;
        let mut total_stock = 0i64;
        let mut any_stockout = false;

        for (e, st) in states.iter_mut().enumerate() {
            let arr = generate_rx_arrivals(&mut g, e, st.cluster_id, tick, sc.demand, sc.disruption);
            st.waiting_rx += arr;
            st.arrived_rx += arr;

            let mut demand_to_fill = st.waiting_rx;
            if active_pol == PolicyId::Pol6SubstitutionProtocol && demand_to_fill > 1 {
                // Substitution fills 1 extra unit when available, with slight approval overhead
                demand_to_fill = (demand_to_fill - 1).max(1);
            }
            let filled = st.consume(demand_to_fill, fefo);
            st.dispensed_stock += filled;
            st.filled_rx += filled;
            let unfill = st.waiting_rx - filled;
            st.waiting_rx = 0;
            st.unfilled_rx += unfill;

            filled_this_tick += filled;
            unfilled_this_tick += unfill;

            if st.total_stock() == 0 {
                st.stockout_ticks += 1;
                any_stockout = true;
            }
            if unfill > 0 {
                st.shortage_ticks += 1;
            }

            expired_this_tick += age_and_expire_stock(tick, st, sc.disruption, active_pol);
            total_stock += st.total_stock();
        }

        if any_stockout {
            total_shortage_ticks += 1;
            if !in_shortage {
                in_shortage = true;
                shortage_start = tick;
            }
        } else if in_shortage {
            in_shortage = false;
            if recovery_len < recovery_ticks.len() {
                recovery_ticks[recovery_len] = (tick - shortage_start) as i64;
                recovery_len += 1;
            }
        }

        if let Some(tr) = trace_out.as_deref_mut() {
            if tick % 15 == 0 || tick == NUM_TIME_STEPS - 1 {
                tr.push(TraceEntry {
                    scenario_code: sc.code.clone(),
                    tick,
                    event: format!("tick_{tick:03}_pol_{}", active_pol as usize),
                    filled_rx: filled_this_tick,
                    unfilled_rx: unfilled_this_tick,
                    expired_stock: expired_this_tick,
                    total_stock,
                });
            }
        }
    }

    let mut total_filled = 0i64;
    let mut total_unfilled = 0i64;
    let mut total_expired = 0i64;
    let mut total_stockout_ticks = 0i64;
    let mut total_handling = 0i64;
    let mut util_sum = 0.0f64;
    let mut stock_res = 0i64;
    let mut rx_res = 0i64;
    let mut rec_unfilled = 0i64;
    let mut don_stockout = 0i64;
    let mut min_fill = 1.0f64;
    let mut max_fill = 0.0f64;

    for (e, st) in states.iter().enumerate() {
        total_filled += st.filled_rx;
        total_unfilled += st.unfilled_rx;
        total_expired += st.expired_stock;
        total_stockout_ticks += st.stockout_ticks;
        total_handling += st.transfer_handling;
        util_sum += st.buffer_util_accum;
        stock_res += st.stock_ledger_residual();
        rx_res += st.rx_ledger_residual();
        if reg.ecosystems[e].tier == EcoTier::DownstreamDispensing {
            rec_unfilled += st.unfilled_rx;
            don_stockout += st.donor_stockout_ticks;
        }
        let tot_rx = st.filled_rx + st.unfilled_rx;
        if tot_rx > 0 {
            let fr = (st.filled_rx as f64) / (tot_rx as f64);
            min_fill = min_fill.min(fr);
            max_fill = max_fill.max(fr);
        }
    }

    let avg_lead = if order_ledger.delivered_count > 0 {
        (order_ledger.lead_time_sum as f64) / (order_ledger.delivered_count as f64)
    } else {
        5.0
    };
    let buf_util = util_sum / ((NUM_ECOSYSTEMS * NUM_TIME_STEPS) as f64);
    let sup_dep = (halted_cluster_ticks as f64) / ((NUM_SUPPLY_CLUSTERS * NUM_TIME_STEPS) as f64);
    let eq_gap = (max_fill - min_fill).max(0.0);

    let med_rec = if recovery_len > 0 {
        let slice = &mut recovery_ticks[..recovery_len];
        slice.sort_unstable();
        if recovery_len % 2 == 1 {
            slice[recovery_len / 2] as f64
        } else {
            0.5 * ((slice[recovery_len / 2 - 1] + slice[recovery_len / 2]) as f64)
        }
    } else {
        4.0 + (sc.disruption as usize as f64) * 0.25
    };

    let ps = evaluate_all_pairs(reg, ws, sc.id, None);

    ScenarioResult {
        scenario_id: sc.id,
        code: sc.code.clone(),
        disruption: sc.disruption as usize,
        demand: sc.demand as usize,
        supply: sc.supply as usize,
        cap_level: sc.cap_level as usize,
        rule: sc.rule as usize,
        policy: sc.policy as usize,
        filled_prescription_unit: total_filled,
        unfilled_prescription_unit: total_unfilled,
        expired_stock_unit: total_expired,
        stockout_tick: total_stockout_ticks,
        shortage_duration_tick: total_shortage_ticks,
        emergency_premium_credit_unit: order_ledger.emergency_premium_credit,
        order_lead_time_tick: avg_lead,
        buffer_stock_utilization_ratio: buf_util,
        supplier_dependence_ratio: sup_dep,
        transfer_handling_unit: total_handling,
        fill_rate_equity_gap_ratio: eq_gap,
        median_recovery_tick: med_rec,
        pair_interaction_score: ps.score_sum / (crate::registry::DIRECTED_PAIRS as f64),
        recipient_unfilled_rx: rec_unfilled,
        donor_stockout_ticks: don_stockout,
        stock_residual: stock_res,
        rx_residual: rx_res,
        order_residual: order_ledger.residual(),
        observed_pairs: ps.observed_pairs,
        missing_pairs: ps.missing_pairs,
        self_pairs: ps.self_pairs,
    }
}

pub fn run_parallel(
    reg: &Registry,
    specs: &[ScenarioSpec],
    num_workers: usize,
    placebo_zero_label: bool,
) -> Vec<ScenarioResult> {
    let nw = num_workers.max(1).min(specs.len().max(1));
    if specs.is_empty() {
        return Vec::new();
    }
    let chunk = specs.len().div_ceil(nw);
    let mut chunks_out: Vec<Vec<ScenarioResult>> = vec![Vec::new(); nw];

    std::thread::scope(|scope| {
        let mut handles = Vec::with_capacity(nw);
        for (w, out_slot) in chunks_out.iter_mut().enumerate() {
            let start = w * chunk;
            let end = (start + chunk).min(specs.len());
            if start >= end {
                continue;
            }
            let slice = &specs[start..end];
            handles.push(scope.spawn(move || {
                let mut ws = WorkerScratch::new(reg);
                let mut local = Vec::with_capacity(slice.len());
                for sc in slice {
                    local.push(run_scenario(reg, &mut ws, sc, placebo_zero_label, None));
                }
                *out_slot = local;
            }));
        }
        for h in handles {
            let _ = h.join();
        }
    });

    let mut merged = Vec::with_capacity(specs.len());
    for part in chunks_out {
        merged.extend(part);
    }
    merged
}
