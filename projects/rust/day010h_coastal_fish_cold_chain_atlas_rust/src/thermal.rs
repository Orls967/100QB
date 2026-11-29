//! Explicit lot temperature, cumulative thermal exposure, quality degradation, and FEFO sorting.

use std::sync::OnceLock;

use crate::config::{AmbientSpec, ALPHA_AGE, ALPHA_EXPOSURE, T_REF_C};

#[derive(Clone)]
pub struct Lot {
    pub hub_idx: usize,
    pub qty_kg: f64,
    pub age_hr: usize,
    pub temp_c: f64,
    pub exposure_ch: f64,
    pub quality: f64,
}

fn diurnal_cos_table() -> &'static [f64; 24] {
    static TABLE: OnceLock<[f64; 24]> = OnceLock::new();
    TABLE.get_or_init(|| {
        let mut arr = [0.0f64; 24];
        for (h, slot) in arr.iter_mut().enumerate() {
            let phase = 2.0 * std::f64::consts::PI * (((h as f64) - 14.0) / 24.0);
            *slot = phase.cos();
        }
        arr
    })
}

/// Synthetic diurnal ambient temperature at hour `step` (0..71).
pub fn ambient_temp_c(amb: &AmbientSpec, step: usize, temp_shift_c: f64) -> f64 {
    amb.t_mean_c + amb.t_amp_c * diurnal_cos_table()[step % 24] + temp_shift_c
}

/// Updates a lot's temperature toward `t_target` at rate `k`, accumulates thermal exposure > T_ref, and updates quality.
pub fn step_lot_thermal(lot: &mut Lot, t_target: f64, k_rate: f64, dt_hr: f64) {
    let t_next = lot.temp_c + k_rate * (t_target - lot.temp_c) * dt_hr;
    lot.temp_c = t_next;
    let excess = (t_next - T_REF_C).max(0.0) * dt_hr;
    lot.exposure_ch += excess;
    lot.age_hr += dt_hr.round() as usize;
    lot.quality = quality_from_exposure(lot.exposure_ch, lot.age_hr as f64);
}

/// Monotonically non-increasing quality index in [0, 100] with respect to thermal exposure and age.
pub fn quality_from_exposure(exposure_ch: f64, age_hr: f64) -> f64 {
    (100.0 - ALPHA_EXPOSURE * exposure_ch.max(0.0) - ALPHA_AGE * age_hr.max(0.0)).clamp(0.0, 100.0)
}

/// Populates `idxs` with lot indices sorted by FEFO (lowest quality / tightest margin served first; tie-break oldest age).
pub fn fefo_order_into(lots: &[Lot], idxs: &mut Vec<usize>) {
    idxs.clear();
    idxs.extend(0..lots.len());
    idxs.sort_by(|&a, &b| {
        lots[a]
            .quality
            .partial_cmp(&lots[b].quality)
            .unwrap()
            .then_with(|| lots[b].age_hr.cmp(&lots[a].age_hr))
    });
}

/// Returns lot indices sorted by FEFO (lowest quality / tightest margin served first; tie-break oldest age).
pub fn fefo_order(lots: &[Lot]) -> Vec<usize> {
    let mut idxs = Vec::with_capacity(lots.len());
    fefo_order_into(lots, &mut idxs);
    idxs
}

/// Evaluates transit arrival quality after `travel_hr` at warming rate `transit_k` toward `t_amb - ice_offset`.
pub fn eval_transit_arrival(lot: &Lot, t_amb: f64, transit_k: f64, ice_offset_c: f64, travel_hr: f64) -> (f64, f64, f64) {
    let t_tgt = (t_amb - ice_offset_c).max(0.0);
    let k_eff = (transit_k * travel_hr).clamp(0.0, 1.0);
    let t_arr = lot.temp_c + k_eff * (t_tgt - lot.temp_c);
    let excess = (0.5 * (lot.temp_c + t_arr) - T_REF_C).max(0.0) * travel_hr;
    let exp_arr = lot.exposure_ch + excess;
    let q_arr = quality_from_exposure(exp_arr, (lot.age_hr as f64) + travel_hr);
    (t_arr, exp_arr, q_arr)
}
