//! Mekanisme pusat panggilan & dispatch ambulans (`answer_and_dispatch_calls`) dan neraca panggilan.

use crate::scenarios::{EmsDisruption, KairosScenario};

#[derive(Clone, Copy, Debug, Default)]
pub struct CallLedger {
    pub initial_pending_call_unit: i64,
    pub incoming_call_unit: i64,
    pub dispatched_call_unit: i64,
    pub abandoned_call_unit: i64,
    pub final_pending_call_unit: i64,
}

impl CallLedger {
    pub fn residual(&self) -> i64 {
        (self.initial_pending_call_unit + self.incoming_call_unit)
            - (self.dispatched_call_unit + self.abandoned_call_unit + self.final_pending_call_unit)
    }
}

#[derive(Clone, Copy, Debug)]
pub struct DispatchState {
    pub pending_calls: i64,
    pub last_dispatched: i64,
    pub unnecessary_dispatch_sum: f64,
    pub under_triage_sum: f64,
    pub critical_response_sum: f64,
    pub ledger: CallLedger,
}

impl DispatchState {
    pub fn new(initial_pending: i64) -> Self {
        Self {
            pending_calls: initial_pending,
            last_dispatched: 0,
            unnecessary_dispatch_sum: 0.0,
            under_triage_sum: 0.0,
            critical_response_sum: 0.0,
            ledger: CallLedger {
                initial_pending_call_unit: initial_pending,
                final_pending_call_unit: initial_pending,
                ..Default::default()
            },
        }
    }
}

pub fn answer_and_dispatch_calls(
    state: &mut DispatchState,
    sc: &KairosScenario,
    tick: usize,
    incoming_calls: i64,
    available_amb_hours: i64,
    road_delay: f64,
    noise_factor: f64,
) {
    let inc = incoming_calls.max(0);
    state.pending_calls += inc;
    state.ledger.incoming_call_unit += inc;

    let cc_outage = match sc.disruption {
        EmsDisruption::D4CallCenterOutage if (240..270).contains(&tick) => 0.50,
        _ => 1.00,
    };

    // POL_3 triase perawat menyaring panggilan non-darurat sehingga dispatch tidak perlu turun
    let triage_filter = if sc.policy == 3 { 0.84 } else { 1.00 };
    let rule_boost = 0.90 + 0.05 * sc.rule.dispatch_score(0.7, 1.0 / road_delay.max(0.5), 0.7, 0.6);

    let max_ans = ((13.0 * sc.capacity_scale() * cc_outage * rule_boost * noise_factor).round() as i64).max(1);
    let cap_dispatch = max_ans.min(available_amb_hours.max(1)).min(state.pending_calls);
    let dispatched = ((cap_dispatch as f64) * triage_filter).round() as i64;
    let dispatched_clamped = dispatched.clamp(0, state.pending_calls);

    state.pending_calls -= dispatched_clamped;
    state.last_dispatched = dispatched_clamped;
    state.ledger.dispatched_call_unit += dispatched_clamped;

    // Panggilan ditinggalkan (abandoned) bila antrean menumpuk
    let abandon_rate = if sc.policy == 3 { 0.08 } else { 0.05 };
    let abandoned = ((state.pending_calls as f64) * abandon_rate * noise_factor).round() as i64;
    let abandoned_clamped = abandoned.clamp(0, state.pending_calls);
    state.pending_calls -= abandoned_clamped;
    state.ledger.abandoned_call_unit += abandoned_clamped;
    state.ledger.final_pending_call_unit = state.pending_calls;

    // Dispatch tidak perlu vs under-triase (trade-off POL_3)
    let unnec_share = if sc.policy == 3 { 0.11 } else { 0.23 };
    let under_share = if sc.policy == 3 { 0.085 } else { 0.032 };
    state.unnecessary_dispatch_sum += (dispatched_clamped as f64) * unnec_share * noise_factor;
    state.under_triage_sum += (inc as f64) * under_share * noise_factor;

    // Waktu respons kritis: POL_1 (penempatan dinamis), POL_5 (cadangan kritis), POL_8 mempercepat respons
    let pol_resp_mult = match sc.policy {
        1 => 0.82,
        5 => 0.76,
        8 => 0.80,
        _ => 1.00,
    };
    let tick_resp = (4.2 * road_delay * pol_resp_mult * noise_factor).clamp(0.5, 25.0);
    state.critical_response_sum += tick_resp;
}

pub fn compute_call_center_metrics(state: &DispatchState) -> (f64, f64, bool) {
    let total_calls = (state.ledger.initial_pending_call_unit + state.ledger.incoming_call_unit).max(1) as f64;
    let dispatch_rate = (state.ledger.dispatched_call_unit as f64) / total_calls;
    let abandon_rate = (state.ledger.abandoned_call_unit as f64) / total_calls;
    let balanced = state.ledger.residual() == 0;
    (dispatch_rate.clamp(0.0, 1.0), abandon_rate.clamp(0.0, 1.0), balanced)
}

pub fn estimate_triage_diversion_ratio(state: &DispatchState) -> f64 {
    let disp = state.ledger.dispatched_call_unit.max(1) as f64;
    (state.unnecessary_dispatch_sum / disp).clamp(0.0, 1.0)
}
