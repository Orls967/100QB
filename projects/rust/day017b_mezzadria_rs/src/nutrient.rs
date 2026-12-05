//! Amendment production, inter-farm shipping, field application with mineralization lag
//! (`apply_amendments_to_fields`), and SOC humification/mineralization with hysteresis.

use crate::rng::Xoshiro256Pp;
use crate::scenarios::{AmendmentRegime, FarmDisturbance, TICKS_PER_CYCLE};

pub const MINERALIZATION_LAG_TICKS: usize = 30;

/// Samples district-level amendment supply pulse for a tick.
pub fn sample_district_amendment_supply(
    rng: &mut Xoshiro256Pp,
    regime: AmendmentRegime,
    disturbance: FarmDisturbance,
    tick: usize,
    district_id: usize,
) -> f64 {
    let cycle = tick / TICKS_PER_CYCLE;
    let tick_in_cycle = tick % TICKS_PER_CYCLE;

    let base = match regime {
        AmendmentRegime::Amd0LowNarrow => 10.0 * rng.next_lognormal(0.0, 0.22),
        AmendmentRegime::Amd1MedPos => 7.5 * rng.next_gamma(3.0, 1.0),
        AmendmentRegime::Amd2HighDistrictCorr => {
            let dist_bias = 1.0 + 0.14 * ((district_id % 3) as f64);
            15.0 * dist_bias * rng.next_gamma(1.9, 1.0)
        }
        AmendmentRegime::Amd3SeasonalOsc => {
            let phase =
                2.0 * std::f64::consts::PI * (tick_in_cycle as f64) / (TICKS_PER_CYCLE as f64);
            13.0 * (1.0 + 0.50 * phase.sin()) * rng.next_lognormal(0.0, 0.25)
        }
        AmendmentRegime::Amd4ZeroInflatedSpike => {
            if rng.next_f64() < 0.60 {
                2.5
            } else {
                42.0 * rng.next_gamma(2.0, 1.0)
            }
        }
    };

    let dist_mult = match disturbance {
        FarmDisturbance::D5ManureShortage if cycle == 1 => 0.60,
        FarmDisturbance::D6ExcessManureLoad if (120..210).contains(&tick) => 1.85,
        FarmDisturbance::D9CompoundRainShortageBreak if (240..300).contains(&tick) => 0.62,
        _ => 1.0,
    };

    (base * dist_mult).max(1.0)
}

pub struct AmendmentParams {
    pub amendment_stock: i64,
    pub produced_unit: i64,
    pub received_unit: i64,
    pub soc_unit: i64,
    pub initial_soc: i64,
    pub is_source_farm: bool,
    pub is_compost_yard: bool,
    pub manure_export_boost: f64,
    pub split_app_delay_factor: f64,
    pub compost_centralization: f64,
    pub coop_trade_boost: f64,
    pub rule_transfer_mult: f64,
    pub storage_factor: f64,
    pub active_cover_frac: f64,
    pub drought_active: bool,
    pub tick: usize,
}

pub struct AmendmentOutcome {
    pub shipped_amendment: i64,
    pub applied_amendment: i64,
    pub applied_manure_n: i64,
    pub applied_compost_n: i64,
    pub humified_c: i64,
    pub mineralized_c: i64,
    pub compost_throughput: i64,
}

/// Core mechanism: `apply_amendments_to_fields`
/// Ships surplus manure/compost, applies amendments to fields with 30-tick mineralization lag,
/// and updates SOC humification/mineralization with hysteresis (`degraded_soil`).
pub fn apply_amendments_to_fields(
    p: &AmendmentParams,
    min_lag_queue: &mut [i64; MINERALIZATION_LAG_TICKS],
    degraded_soil: &mut bool,
) -> AmendmentOutcome {
    let available = p.amendment_stock + p.produced_unit + p.received_unit;

    // Inter-farm shipping: source farms & depots export more under POL_3 / POL_7
    let base_ship_rate = if p.is_source_farm { 0.22 } else { 0.06 };
    let ship_rate = (base_ship_rate
        * (1.0 + p.manure_export_boost * 2.2 + 0.6 * p.coop_trade_boost)
        * p.rule_transfer_mult)
        .clamp(0.02, 0.72);
    let shipped_amendment = ((available as f64) * ship_rate).round() as i64;
    let shipped_amendment = shipped_amendment.clamp(0, available);

    let after_ship = available - shipped_amendment;

    // Field application fraction reduced slightly when split-application (POL_5) holds stock
    let base_app_rate = if p.is_compost_yard { 0.30 } else { 0.42 };
    let app_rate = (base_app_rate
        * (1.0 - 0.30 * p.split_app_delay_factor)
        * (0.85 + 0.15 * p.storage_factor))
        .clamp(0.08, 0.75);
    let applied_amendment = ((after_ship as f64) * app_rate).round() as i64;
    let applied_amendment = applied_amendment.clamp(0, after_ship);

    // Split applied amendment into raw manure vs stabilized compost N
    let compost_share = (0.28 + 0.35 * p.compost_centralization).clamp(0.15, 0.80);
    let immediate_manure = ((applied_amendment as f64) * (1.0 - compost_share) * 0.55).round() as i64;
    let compost_portion = applied_amendment - ((applied_amendment as f64) * (1.0 - compost_share)).round() as i64;

    // Mineralization lag queue (30 ticks)
    let slot = p.tick % MINERALIZATION_LAG_TICKS;
    let matured_n = min_lag_queue[slot];
    let drought_mult = if p.drought_active { 0.65 } else { 1.0 };
    min_lag_queue[slot] = ((applied_amendment as f64) * 0.35 * drought_mult).round() as i64;

    let applied_manure_n = (immediate_manure + matured_n).max(0);
    let applied_compost_n = (compost_portion.max(0) as f64 * 0.48).round() as i64;

    // SOC humification & mineralization with hysteresis (collapse < 40%, recover >= 60%)
    let humif_rate = if *degraded_soil { 0.14 } else { 0.24 };
    let cover_residue_c = (p.active_cover_frac * 5.5).round() as i64;
    let humified_c = ((applied_amendment as f64) * humif_rate * (1.0 + 0.25 * p.compost_centralization))
        .round() as i64
        + cover_residue_c;

    let min_c_rate = if *degraded_soil { 0.012 } else { 0.008 };
    let mineralized_c = ((p.soc_unit as f64) * min_c_rate).round() as i64;
    let mineralized_c = mineralized_c.clamp(0, p.soc_unit);

    let next_soc = p.soc_unit + humified_c - mineralized_c;
    if next_soc < (p.initial_soc as f64 * 0.40) as i64 {
        *degraded_soil = true;
    } else if next_soc >= (p.initial_soc as f64 * 0.60) as i64 {
        *degraded_soil = false;
    }

    let compost_throughput = if p.is_compost_yard {
        ((applied_amendment + shipped_amendment) as f64 * (1.0 + p.compost_centralization)).round()
            as i64
    } else {
        compost_portion
    };

    AmendmentOutcome {
        shipped_amendment,
        applied_amendment,
        applied_manure_n,
        applied_compost_n,
        humified_c,
        mineralized_c,
        compost_throughput,
    }
}

/// Hand-calculated deterministic fixture for `apply_amendments_to_fields`.
pub fn verify_nutrient_fixture() -> bool {
    let mut lag_q = [0i64; MINERALIZATION_LAG_TICKS];
    let mut degraded = false;
    let mut p = AmendmentParams {
        amendment_stock: 400,
        produced_unit: 100,
        received_unit: 50,
        soc_unit: 1200,
        initial_soc: 1200,
        is_source_farm: true,
        is_compost_yard: false,
        manure_export_boost: 0.45,
        split_app_delay_factor: 0.0,
        compost_centralization: 0.0,
        coop_trade_boost: 0.0,
        rule_transfer_mult: 1.0,
        storage_factor: 1.0,
        active_cover_frac: 0.25,
        drought_active: false,
        tick: 0,
    };
    let out0 = apply_amendments_to_fields(&p, &mut lag_q, &mut degraded);
    p.tick = 30;
    let out30 = apply_amendments_to_fields(&p, &mut lag_q, &mut degraded);
    let rem_stock = 400 + 100 + 50 - out0.shipped_amendment - out0.applied_amendment;
    out0.shipped_amendment > 0
        && out0.applied_amendment > 0
        && rem_stock >= 0
        && out30.applied_manure_n > out0.applied_manure_n
        && !degraded
}
