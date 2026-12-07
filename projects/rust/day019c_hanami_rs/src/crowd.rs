//! Mekanisme kerumunan dan luapan parkir (`route_and_crowd_visitors`).

use crate::routing::compute_routing_decision;
use crate::scenarios::{Disruption, ScenarioParams};

#[derive(Clone, Copy, Debug)]
pub struct CrowdState {
    pub peak_crowd_unit: f64,
    pub hotspot_visitors: f64,
    pub secondary_visitors: f64,
    pub parking_overflow_unit: f64,
    pub local_income_gap_sum: f64,
}

impl CrowdState {
    pub fn new() -> Self {
        Self {
            peak_crowd_unit: 0.0,
            hotspot_visitors: 0.0,
            secondary_visitors: 0.0,
            parking_overflow_unit: 0.0,
            local_income_gap_sum: 0.0,
        }
    }
}

impl Default for CrowdState {
    fn default() -> Self {
        Self::new()
    }
}

pub fn route_and_crowd_visitors(
    state: &mut CrowdState,
    params: &ScenarioParams,
    tick: usize,
    season: usize,
    admitted_visitors: i64,
    noise_factor: f64,
) {
    let dec = compute_routing_decision(params, tick, season, noise_factor);
    let adm = (admitted_visitors.max(0) as f64) * noise_factor;

    let hs = adm * dec.hotspot_share;
    let sec = adm * dec.secondary_share;
    state.hotspot_visitors = hs;
    state.secondary_visitors = sec;

    // Kerumunan puncak pada titik populer (POL_1 reservasi meredam lonjakan puncak; POL_3, POL_5, POL_8 menekan kerumunan puncak)
    let res_smooth = if params.policy == 1 || params.policy == 8 { 0.84 } else { 1.00 };
    let crowd_pressure = ((hs * 1.35 + sec * 0.45) * res_smooth).max(0.1);
    state.peak_crowd_unit = state.peak_crowd_unit.max(crowd_pressure);

    // Luapan parkir: POL_4 akses hanya angkutan menurunkan luapan; D4 menaikkan luapan
    let shuttle_mult = if params.policy == 4 { 0.35 } else { 1.00 };
    let d4_mult = if matches!(params.disruption, Disruption::D4ShuttleBreakdown if (240..270).contains(&tick)) {
        1.75
    } else {
        1.00
    };
    let cap_park = 14.0 * params.capacity_multiplier();
    let overflow = ((adm - cap_park).max(0.0) * shuttle_mult * d4_mult).max(0.0);
    state.parking_overflow_unit += overflow;
    state.local_income_gap_sum += dec.local_income_gap;
}
