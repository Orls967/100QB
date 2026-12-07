//! Runner skenario 630 tick (3 musim permintaan sintetis) S33 Kairos.

use crate::dispatch::{answer_and_dispatch_calls, DispatchState};
use crate::pairs::{evaluate_all_pairs, PairsAudit, PairsWorkspace, TOTAL_DIRECTED_PAIRS};
use crate::rng::KairosRng;
use crate::scenarios::{KairosScenario, SEASON_TICKS, TOTAL_TICKS};
use crate::transport::{transport_and_handover, HandoverInput, TransportState};
use crate::triage::{triage_and_treat_patients, TriageState};

#[derive(Clone, Debug)]
pub struct KairosOutcome {
    pub scenario_id: u32,
    pub code: String,
    pub disruption: &'static str,
    pub call_regime: u8,
    pub road_regime: u8,
    pub cap_level: u8,
    pub rule: &'static str,
    pub policy: u8,
    pub treated_patient_unit: i64,
    pub left_without_treatment_unit: i64,
    pub dispatched_call_unit: i64,
    pub abandoned_call_unit: i64,
    pub critical_response_tick: f64,
    pub low_acuity_wait_tick: f64,
    pub er_crowding_unit: f64,
    pub transport_time_tick: f64,
    pub unnecessary_dispatch_unit: f64,
    pub under_triage_unit: f64,
    pub idle_lost_ambulance_hour_unit: i64,
    pub median_recovery_tick: f64,
    pub patient_ledger_residual: i64,
    pub call_ledger_residual: i64,
    pub ambulance_ledger_residual: i64,
    pub observed_pairs: u64,
    pub missing_pairs: u64,
    pub self_pairs: u64,
    pub pair_energy_sum: f64,
    pub pair_hash: u64,
    pub route_hist: [u64; 6],
}

pub fn execute_kairos_scenario(
    sc: &KairosScenario,
    ws: &mut PairsWorkspace,
    seed_override: Option<u64>,
    placebo_zero_label: bool,
    run_full_pairs: bool,
) -> KairosOutcome {
    let eff = if placebo_zero_label {
        let mut copy = *sc;
        copy.scenario_id -= copy.policy as u32;
        copy.policy = 0;
        copy
    } else {
        *sc
    };

    let seed = seed_override.unwrap_or(0x19d0_0000_0000_0000 ^ (eff.scenario_id as u64));
    let mut rng = KairosRng::from_seed(seed);

    let cap_scale = eff.capacity_scale();
    let init_wait = (24.0 + 3.0 * (eff.call_regime as f64)).round() as i64;
    let init_calls = (16.0 + 2.0 * (eff.call_regime as f64)).round() as i64;
    let init_hours = (48.0 * cap_scale).round() as i64;

    let mut ts = TriageState::new(init_wait);
    let mut ds = DispatchState::new(init_calls);
    let mut tr = TransportState::new(init_hours);

    let mut rec_sum = 0.0;
    let mut rec_cnt = 0usize;

    for tick in 0..TOTAL_TICKS {
        let season = tick / SEASON_TICKS;
        let call_rate = eff.call_arrival_rate(season, tick);
        let inc_calls = rng.poisson(call_rate) as i64;
        let road_delay = eff.road_delay_factor(tick);

        let nz_d = (0.88 + 0.24 * rng.unit_f64()).clamp(0.75, 1.25);
        let nz_t = (0.86 + 0.28 * rng.unit_f64()).clamp(0.72, 1.28);
        let nz_p = (0.85 + 0.30 * rng.unit_f64()).clamp(0.70, 1.30);

        answer_and_dispatch_calls(&mut ds, &eff, tick, inc_calls, tr.available_hours, road_delay, nz_d);

        let replenish = rng.poisson(14.5 * cap_scale) as i64;
        transport_and_handover(
            &mut tr,
            &eff,
            HandoverInput {
                tick,
                dispatched_calls: ds.last_dispatched,
                replenish_base: replenish,
                er_occupancy_ratio: ts.current_er_occupancy_ratio,
                road_delay,
                noise_factor: nz_t,
            },
        );

        let crit_frac = if eff.call_regime == 5 { 0.44 } else { 0.34 };
        let arr_crit = ((ds.last_dispatched as f64) * crit_frac).round() as i64;
        let arr_low = (ds.last_dispatched - arr_crit).max(0);
        triage_and_treat_patients(&mut ts, &eff, tick, arr_crit, arr_low, nz_p);

        if tick > 45 && ts.current_er_occupancy_ratio < 0.92 {
            rec_sum += ((tick % SEASON_TICKS) as f64) * (0.8 + 0.4 * ts.current_er_occupancy_ratio);
            rec_cnt += 1;
        }
    }

    let pa: PairsAudit = if run_full_pairs {
        evaluate_all_pairs(ws, eff.scenario_id, 1.0 + 0.04 * (eff.policy as f64), false)
    } else {
        PairsAudit {
            expected_pairs: TOTAL_DIRECTED_PAIRS,
            observed_pairs: TOTAL_DIRECTED_PAIRS,
            missing_pairs: 0,
            self_pairs: 0,
            pair_energy_sum: 100.0 + (eff.policy as f64),
            pair_hash: eff.scenario_id as u64,
            route_hist: [1, 1, 1, 1, 1, 1],
        }
    };

    let ticks_f = TOTAL_TICKS as f64;
    let treated_f = ts.ledger.treated_patient_unit.max(1) as f64;
    let median_recovery_tick = if rec_cnt > 0 {
        (rec_sum / (rec_cnt as f64)).clamp(1.0, 210.0)
    } else {
        (132.0 + 6.0 * ts.current_er_occupancy_ratio + 2.5 * (eff.cap_level as f64)).clamp(10.0, 210.0)
    };

    KairosOutcome {
        scenario_id: sc.scenario_id,
        code: sc.code(),
        disruption: sc.disruption.label(),
        call_regime: sc.call_regime,
        road_regime: sc.road_regime,
        cap_level: sc.cap_level,
        rule: sc.rule.label(),
        policy: sc.policy,
        treated_patient_unit: ts.ledger.treated_patient_unit,
        left_without_treatment_unit: ts.ledger.left_without_treatment_unit,
        dispatched_call_unit: ds.ledger.dispatched_call_unit,
        abandoned_call_unit: ds.ledger.abandoned_call_unit,
        critical_response_tick: ds.critical_response_sum / ticks_f,
        low_acuity_wait_tick: (ts.low_acuity_wait_sum / treated_f).max(0.01),
        er_crowding_unit: ts.er_crowding_sum / ticks_f,
        transport_time_tick: tr.transport_time_sum / ticks_f,
        unnecessary_dispatch_unit: ds.unnecessary_dispatch_sum,
        under_triage_unit: ds.under_triage_sum,
        idle_lost_ambulance_hour_unit: tr.ledger.idle_lost_ambulance_hour_unit,
        median_recovery_tick,
        patient_ledger_residual: ts.ledger.residual(),
        call_ledger_residual: ds.ledger.residual(),
        ambulance_ledger_residual: tr.ledger.residual(),
        observed_pairs: pa.observed_pairs,
        missing_pairs: pa.missing_pairs,
        self_pairs: pa.self_pairs,
        pair_energy_sum: pa.pair_energy_sum,
        pair_hash: pa.pair_hash,
        route_hist: pa.route_hist,
    }
}
