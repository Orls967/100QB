//! Mekanisme sponsor komunitas, kapasitas relawan bersama (`POL_1 x POL_2`),
//! lingkaran mentor (`POL_7`), dan burnout sponsor (`D7_SponsorDropout`).

use crate::scenarios::{Disruption, ScenarioParams};

#[derive(Clone, Copy, Debug)]
pub struct SponsorState {
    pub active_sponsors: f64,
    pub sponsor_load: f64,
    pub sponsor_burnout_unit: f64,
    pub mentor_stability_idx: f64,
    pub volunteer_contention_factor: f64,
}

impl SponsorState {
    pub fn new(cap_mult: f64) -> Self {
        Self {
            active_sponsors: 90.0 * cap_mult,
            sponsor_load: 0.45,
            sponsor_burnout_unit: 0.0,
            mentor_stability_idx: 0.78,
            volunteer_contention_factor: 1.0,
        }
    }
}

pub fn step_sponsorship(
    state: &mut SponsorState,
    params: &ScenarioParams,
    tick: usize,
    placed_households: i64,
    noise_factor: f64,
) -> f64 {
    let pol_expansion = match params.policy {
        1 => 1.38, // POL_1 memperluas pemasangan sponsor namun menaikkan beban & burnout
        7 => 1.12, // POL_7 lingkaran mentor
        8 => 1.18, // POL_8 paket POL_2 + POL_7 berbagi anggaran
        _ => 1.00,
    };

    let dropout_shock = match params.disruption {
        Disruption::D7SponsorDropout if (300..330).contains(&tick) => 0.65,
        Disruption::D6FundingCut if (210..420).contains(&tick) => 0.82,
        _ => 1.00,
    };

    let demand_pressure = (placed_households as f64) * 0.06 * pol_expansion;
    let effective_pool = (state.active_sponsors * dropout_shock).max(15.0);
    state.sponsor_load = ((demand_pressure + 0.35 * state.sponsor_load) / (effective_pool * 0.14)).clamp(0.15, 2.20);

    // Burnout meningkat non-linier ketika beban melampaui 0.95
    let excess_load = (state.sponsor_load - 0.85).max(0.0);
    let burnout_tick = (excess_load * excess_load * 1.45 * pol_expansion * noise_factor).clamp(0.0, 12.0);
    state.sponsor_burnout_unit += burnout_tick;

    // Perebutan kapasitas relawan untuk interaksi POL_1 x POL_2
    state.volunteer_contention_factor = match params.policy {
        1 => 0.95,
        2 => 0.93,
        8 => 0.88,
        _ => 1.00,
    };

    // Stabilitas mentor (POL_7 & POL_8)
    let mentor_boost = match params.policy {
        7 => 0.14,
        8 => 0.10,
        _ => 0.0,
    };
    state.mentor_stability_idx = (0.76 + mentor_boost - 0.08 * excess_load).clamp(0.35, 0.98);

    // Kembalikan faktor penguat dukungan sponsor untuk hunian dan bahasa
    (0.92 + 0.18 * pol_expansion * state.mentor_stability_idx - 0.06 * excess_load).clamp(0.65, 1.38)
}
