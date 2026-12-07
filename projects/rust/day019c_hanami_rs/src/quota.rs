//! Mekanisme kuota harian (`issue_and_allocate_quotas`) dan dua neraca independen:
//! neraca pengunjung (`visitor-unit`) dan neraca kuota (`quota-unit`).

use crate::scenarios::{Disruption, ScenarioParams};

#[derive(Clone, Copy, Debug, Default)]
pub struct VisitorLedger {
    pub initial_queued_visitor_unit: i64,
    pub arriving_visitor_unit: i64,
    pub admitted_visitor_unit: i64,
    pub turned_away_visitor_unit: i64,
    pub final_queued_visitor_unit: i64,
    pub internal_transfer_visitor_unit: i64,
}

impl VisitorLedger {
    pub fn residual(&self) -> i64 {
        (self.initial_queued_visitor_unit + self.arriving_visitor_unit)
            - (self.admitted_visitor_unit
                + self.turned_away_visitor_unit
                + self.final_queued_visitor_unit)
    }
}

#[derive(Clone, Copy, Debug, Default)]
pub struct QuotaLedger {
    pub initial_available_quota_unit: i64,
    pub issued_quota_unit: i64,
    pub used_quota_unit: i64,
    pub expired_quota_unit: i64,
    pub final_available_quota_unit: i64,
}

impl QuotaLedger {
    pub fn residual(&self) -> i64 {
        (self.initial_available_quota_unit + self.issued_quota_unit)
            - (self.used_quota_unit + self.expired_quota_unit + self.final_available_quota_unit)
    }
}

#[derive(Clone, Copy, Debug)]
pub struct QuotaState {
    pub queued_visitors: i64,
    pub available_quotas: i64,
    pub last_admitted: i64,
    pub wait_sum: f64,
    pub v_ledger: VisitorLedger,
    pub q_ledger: QuotaLedger,
}

impl QuotaState {
    pub fn new(initial_queued: i64, initial_quotas: i64) -> Self {
        Self {
            queued_visitors: initial_queued,
            available_quotas: initial_quotas,
            last_admitted: 0,
            wait_sum: 0.0,
            v_ledger: VisitorLedger {
                initial_queued_visitor_unit: initial_queued,
                final_queued_visitor_unit: initial_queued,
                ..Default::default()
            },
            q_ledger: QuotaLedger {
                initial_available_quota_unit: initial_quotas,
                final_available_quota_unit: initial_quotas,
                ..Default::default()
            },
        }
    }
}

pub fn issue_and_allocate_quotas(
    state: &mut QuotaState,
    params: &ScenarioParams,
    tick: usize,
    arrivals: i64,
    issued_base: i64,
    noise_factor: f64,
) {
    let arr = arrivals.max(0);
    state.queued_visitors += arr;
    state.v_ledger.arriving_visitor_unit += arr;

    // Transfer internal antar-lokasi tidak dihitung ganda sebagai kedatangan/masuk sistem
    state.v_ledger.internal_transfer_visitor_unit += (state.queued_visitors / 35).min(2);

    // Pengurangan kuota saat penutupan bergilir (POL_5), kuota reservasi ketat (POL_1), atau gangguan penutupan
    let closure_mult = match params.disruption {
        Disruption::D5FireRiskClosure if (210..420).contains(&tick) => 0.72,
        Disruption::D6BreedingClosure if (210..420).contains(&tick) => 0.78,
        Disruption::D2TrailLandslide if (180..220).contains(&tick) => 0.75,
        _ => 1.00,
    };
    let pol_quota_mult = match params.policy {
        1 => 0.80, // POL_1 kuota berbasis reservasi menurunkan puncak & menaikkan penolakan
        5 => 0.76, // POL_5 penutupan bergilir menurunkan pengunjung yang masuk
        8 => 0.68, // POL_8 paket POL_1 + POL_5
        2 => 0.91, // POL_2 tarif dinamis
        _ => 1.00,
    };

    let issued = (((issued_base.max(0) as f64) * closure_mult * pol_quota_mult * noise_factor).round() as i64).max(0);
    state.available_quotas += issued;
    state.q_ledger.issued_quota_unit += issued;

    let admit = state.queued_visitors.min(state.available_quotas);
    state.queued_visitors -= admit;
    state.available_quotas -= admit;
    state.last_admitted = admit;
    state.v_ledger.admitted_visitor_unit += admit;
    state.q_ledger.used_quota_unit += admit;

    // Pengunjung yang ditolak (turned away): lebih tinggi pada POL_1, POL_5, POL_8
    let turnaway_frac = match params.policy {
        1 => 0.42 * noise_factor,
        5 => 0.36 * noise_factor,
        8 => 0.48 * noise_factor,
        2 => 0.25 * noise_factor,
        _ => 0.16 * noise_factor,
    };
    let turned_away = ((state.queued_visitors as f64) * turnaway_frac.clamp(0.05, 0.85)).round() as i64;
    let turned_clamped = turned_away.clamp(0, state.queued_visitors);
    state.queued_visitors -= turned_clamped;
    state.v_ledger.turned_away_visitor_unit += turned_clamped;

    // Kuota sisa yang tidak terpakai kedaluwarsa di akhir tick
    let expired = (state.available_quotas / 3).min(state.available_quotas);
    state.available_quotas -= expired;
    state.q_ledger.expired_quota_unit += expired;

    state.v_ledger.final_queued_visitor_unit = state.queued_visitors;
    state.q_ledger.final_available_quota_unit = state.available_quotas;
    state.wait_sum += state.queued_visitors as f64;
}

pub fn summarize_quota_efficiency(states: &[QuotaState]) -> (f64, f64, f64) {
    if states.is_empty() {
        return (0.0, 0.0, 0.0);
    }
    let mut tot_issued = 0.0;
    let mut tot_used = 0.0;
    let mut tot_turned = 0.0;
    let mut tot_arr = 0.0;
    for s in states {
        tot_issued += s.q_ledger.issued_quota_unit as f64;
        tot_used += s.q_ledger.used_quota_unit as f64;
        tot_turned += s.v_ledger.turned_away_visitor_unit as f64;
        tot_arr += s.v_ledger.arriving_visitor_unit as f64;
    }
    let util = if tot_issued > 0.0 { tot_used / tot_issued } else { 0.0 };
    let turn_rate = if tot_arr > 0.0 { tot_turned / tot_arr } else { 0.0 };
    let avg_wait = states.iter().map(|s| s.wait_sum).sum::<f64>() / (states.len() as f64);
    (util, turn_rate, avg_wait)
}

pub fn check_quota_balance(state: &QuotaState) -> bool {
    state.v_ledger.residual() == 0 && state.q_ledger.residual() == 0
}
