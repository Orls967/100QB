//! Mekanisme tempuh ambulans & serah terima IGD (`transport_and_handover`) dan neraca jam ambulans.

use crate::scenarios::{EmsDisruption, KairosScenario};

#[derive(Clone, Copy, Debug, Default)]
pub struct AmbulanceLedger {
    pub initial_available_ambulance_hour_unit: i64,
    pub replenished_ambulance_hour_unit: i64,
    pub used_ambulance_hour_unit: i64,
    pub idle_lost_ambulance_hour_unit: i64,
    pub final_available_ambulance_hour_unit: i64,
}

impl AmbulanceLedger {
    pub fn residual(&self) -> i64 {
        (self.initial_available_ambulance_hour_unit + self.replenished_ambulance_hour_unit)
            - (self.used_ambulance_hour_unit
                + self.idle_lost_ambulance_hour_unit
                + self.final_available_ambulance_hour_unit)
    }
}

#[derive(Clone, Copy, Debug)]
pub struct TransportState {
    pub available_hours: i64,
    pub transport_time_sum: f64,
    pub false_alert_units: f64,
    pub ledger: AmbulanceLedger,
}

impl TransportState {
    pub fn new(initial_hours: i64) -> Self {
        Self {
            available_hours: initial_hours,
            transport_time_sum: 0.0,
            false_alert_units: 0.0,
            ledger: AmbulanceLedger {
                initial_available_ambulance_hour_unit: initial_hours,
                final_available_ambulance_hour_unit: initial_hours,
                ..Default::default()
            },
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub struct HandoverInput {
    pub tick: usize,
    pub dispatched_calls: i64,
    pub replenish_base: i64,
    pub er_occupancy_ratio: f64,
    pub road_delay: f64,
    pub noise_factor: f64,
}

pub fn transport_and_handover(
    state: &mut TransportState,
    sc: &KairosScenario,
    input: HandoverInput,
) {
    let tick = input.tick;
    let dispatched_calls = input.dispatched_calls;
    let replenish_base = input.replenish_base;
    let er_occupancy_ratio = input.er_occupancy_ratio;
    let road_delay = input.road_delay;
    let noise_factor = input.noise_factor;
    let fleet_short = match sc.disruption {
        EmsDisruption::D5FleetShortage if (210..420).contains(&tick) => 0.72,
        _ => 1.00,
    };
    let replenished = (((replenish_base.max(0) as f64) * fleet_short * noise_factor).round() as i64).max(0);
    state.available_hours += replenished;
    state.ledger.replenished_ambulance_hour_unit += replenished;

    // Jam ambulans dipakai untuk angkut + serah terima
    let used = state.available_hours.min(dispatched_calls.max(0));
    state.available_hours -= used;
    state.ledger.used_ambulance_hour_unit += used;

    // Jam menganggur akibat serah terima tertahan (D3_ERBoarding) atau penempatan dinamis (POL_1)
    let boarding_penalty = if matches!(sc.disruption, EmsDisruption::D3ERBoarding if (180..220).contains(&tick)) {
        1.55
    } else {
        1.00
    };
    let idle_rate = match sc.policy {
        1 => 0.16, // POL_1 penempatan dinamis menaikkan jam menganggur reposisi
        7 => 0.05, // POL_7 pra-notifikasi mempercepat serah terima
        8 => 0.11, // POL_8 paket POL_1 + POL_7
        _ => 0.08,
    };
    let idle_raw = ((state.available_hours as f64) * idle_rate * (0.7 + 0.3 * er_occupancy_ratio) * boarding_penalty * noise_factor)
        .round() as i64;
    let idle_clamped = idle_raw.clamp(0, state.available_hours);
    state.available_hours -= idle_clamped;
    state.ledger.idle_lost_ambulance_hour_unit += idle_clamped;
    state.ledger.final_available_ambulance_hour_unit = state.available_hours;

    // Waktu angkut: POL_2 pengalihan IGD memperpanjang angkut; POL_6 helikopter memperpendek
    let diversion_detour = if sc.policy == 2 { 1.28 } else if sc.policy == 6 { 0.82 } else { 1.00 };
    let tick_trans = (5.4 * road_delay * diversion_detour * noise_factor).clamp(0.8, 30.0);
    state.transport_time_sum += tick_trans;

    if sc.policy == 7 || sc.policy == 8 {
        state.false_alert_units += 1.4 * noise_factor;
    } else {
        state.false_alert_units += 0.3 * noise_factor;
    }
}

pub fn compute_handover_efficiency(state: &TransportState) -> (f64, f64, bool) {
    let total_hrs = (state.ledger.initial_available_ambulance_hour_unit + state.ledger.replenished_ambulance_hour_unit).max(1) as f64;
    let used_ratio = (state.ledger.used_ambulance_hour_unit as f64) / total_hrs;
    let idle_ratio = (state.ledger.idle_lost_ambulance_hour_unit as f64) / total_hrs;
    let balanced = state.ledger.residual() == 0;
    (used_ratio.clamp(0.0, 1.0), idle_ratio.clamp(0.0, 1.0), balanced)
}
