//! Land conversion, corridor fragmentation, lagged propagule restoration
//! (`advance_conversion_and_recovery`), and fishpond water exchange.

use crate::scenarios::Disturbance;

pub const RESTORATION_LAG_TICKS: usize = 60;

/// Input parameters for `advance_conversion_and_recovery`.
pub struct LandChangeParams {
    pub cover_unit: i64,
    pub max_cover_unit: i64,
    pub initial_bed_unit: i64,
    pub bed_unit: i64,
    pub stressed_substrate: bool,
    pub surge_exposure: f64,
    pub conversion_pressure: f64,
    pub recovery_rate: f64,
    pub zoning_protection: f64,
    pub restoration_boost: f64,
    pub restoration_budget_cap: f64,
    pub corridor_boost: f64,
    pub rule_recovery_mult: f64,
    pub rule_corridor_mult: f64,
    pub disturbance: Disturbance,
    pub tick: usize,
    pub cluster_id: usize,
}

/// Core mechanism: `advance_conversion_and_recovery`
/// Computes recruitment (with restoration lag queue), natural/surge/salinity mortality,
/// and land conversion cover loss.
pub fn advance_conversion_and_recovery(
    p: &LandChangeParams,
    lag_queue: &mut [i64; RESTORATION_LAG_TICKS],
) -> (i64, i64, i64, f64) {
    let slot = p.tick % RESTORATION_LAG_TICKS;
    let matured_from_lag = lag_queue[slot];
    lag_queue[slot] = 0;

    let headroom = (p.max_cover_unit - p.cover_unit).max(0);
    let burial_thresh = (p.initial_bed_unit as f64 * 2.2) as i64;
    let substrate_factor = if p.stressed_substrate {
        0.45
    } else if p.bed_unit > burial_thresh {
        0.50
    } else {
        1.0
    };

    let salinity_penalty = if p.disturbance == Disturbance::D8SalinityStress
        && (p.cluster_id == 1 || p.cluster_id == 3 || p.cluster_id == 5)
        && (150..210).contains(&p.tick)
    {
        0.55
    } else {
        1.0
    };

    // Natural recruitment + matured propagules from 60-tick lag queue
    let natural_rec = ((headroom as f64)
        * p.recovery_rate
        * 0.035
        * substrate_factor
        * salinity_penalty
        * p.rule_recovery_mult)
        .round() as i64;
    let recruitment = (natural_rec + matured_from_lag).max(0);

    // Enqueue new restoration propagules subject to shared land/budget cap
    let new_planted = ((headroom as f64)
        * (p.restoration_boost + 0.35 * p.corridor_boost)
        * p.restoration_budget_cap
        * 0.045
        * p.rule_corridor_mult)
        .round() as i64;
    lag_queue[slot] = new_planted.max(0);

    // Mortality from surge exposure, substrate hysteresis collapse, and salinity stress
    let stress_mult = if p.stressed_substrate { 1.8 } else { 1.0 };
    let sal_mort = if salinity_penalty < 1.0 { 0.015 } else { 0.0 };
    let mort_rate = (0.004 + 0.018 * p.surge_exposure * stress_mult + sal_mort).clamp(0.0, 0.25);
    let mortality = ((p.cover_unit as f64) * mort_rate).round() as i64;
    let mortality = mortality.clamp(0, p.cover_unit);

    let remaining_after_mort = p.cover_unit - mortality;

    // Land conversion pressure reduced by protection zoning (POL_1)
    let mut conv_mult = 1.0 - p.zoning_protection;
    if p.disturbance == Disturbance::D7LandConversionCorridor
        && (3..=5).contains(&p.cluster_id)
        && (180..225).contains(&p.tick)
    {
        conv_mult *= 2.4;
    } else if p.disturbance == Disturbance::D9CompoundStormConversion
        && (2..=4).contains(&p.cluster_id)
        && (250..290).contains(&p.tick)
    {
        conv_mult *= 2.1;
    }

    let conv_rate = (p.conversion_pressure * 0.016 * conv_mult.max(0.05)).clamp(0.0, 0.18);
    let converted = ((remaining_after_mort as f64) * conv_rate).round() as i64;
    let converted = converted.clamp(0, remaining_after_mort);

    let corridor_contrib = ((p.cover_unit + recruitment - mortality - converted) as f64
        / (p.max_cover_unit.max(1) as f64))
        * (1.0 + 0.15 * p.corridor_boost);

    (
        recruitment,
        mortality,
        converted,
        corridor_contrib.clamp(0.0, 1.25),
    )
}

/// Computes synthetic fishpond water exchange (water-unit) under zoning land penalty (POL_1)
/// and retention gate blockage penalty (POL_5).
pub fn compute_fishpond_exchange(
    land_area_unit: i64,
    fishpond_land_penalty: f64,
    gate_exchange_penalty: f64,
    surge_exposure: f64,
    cap_factor: f64,
) -> i64 {
    let eff_land = (1.0 - fishpond_land_penalty).clamp(0.3, 1.0);
    let eff_gate = (1.0 - gate_exchange_penalty).clamp(0.3, 1.0);
    let exchange = (land_area_unit as f64)
        * 0.18
        * eff_land
        * eff_gate
        * (0.85 + 0.15 * cap_factor)
        * (1.0 - 0.15 * surge_exposure.min(1.5));
    (exchange.round() as i64).max(1)
}

/// Hand-calculated deterministic fixture for `advance_conversion_and_recovery`.
pub fn verify_land_change_fixture() -> bool {
    let mut lag_q = [0i64; RESTORATION_LAG_TICKS];
    let mut p = LandChangeParams {
        cover_unit: 500,
        max_cover_unit: 1000,
        initial_bed_unit: 1000,
        bed_unit: 1000,
        stressed_substrate: false,
        surge_exposure: 0.3,
        conversion_pressure: 0.2,
        recovery_rate: 0.15,
        zoning_protection: 0.0,
        restoration_boost: 0.52,
        restoration_budget_cap: 1.0,
        corridor_boost: 0.0,
        rule_recovery_mult: 1.0,
        rule_corridor_mult: 1.0,
        disturbance: Disturbance::D0Nominal,
        tick: 0,
        cluster_id: 2,
    };
    let (rec0, mort0, conv0, _) = advance_conversion_and_recovery(&p, &mut lag_q);
    p.tick = 60;
    let (rec60, _, _, _) = advance_conversion_and_recovery(&p, &mut lag_q);
    mort0 >= 0 && conv0 >= 0 && rec60 > rec0
}
