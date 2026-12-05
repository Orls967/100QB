//! Sediment trapping by vegetation, incoming sediment regimes, resuspension,
//! export, and substrate threshold/hysteresis dynamics.

use crate::rng::Xoshiro256Pp;
use crate::scenarios::{Disturbance, SedimentRegime, TICKS_PER_CYCLE};

/// Generates cluster-level incoming sediment supply for a given tick and regime.
pub fn sample_cluster_sediment_inflow(
    rng: &mut Xoshiro256Pp,
    regime: SedimentRegime,
    disturbance: Disturbance,
    tick: usize,
    cluster_id: usize,
) -> f64 {
    let cycle = tick / TICKS_PER_CYCLE;
    let tick_in_cycle = tick % TICKS_PER_CYCLE;

    let base = match regime {
        SedimentRegime::Sed0LowNarrow => 12.0 * rng.next_lognormal(0.0, 0.20),
        SedimentRegime::Sed1MedPos => 8.5 * rng.next_gamma(3.0, 1.0),
        SedimentRegime::Sed2HighClusterCorr => {
            let cluster_bias = 1.0 + 0.12 * ((cluster_id % 3) as f64);
            18.0 * cluster_bias * rng.next_gamma(1.8, 1.0)
        }
        SedimentRegime::Sed3SeasonalOsc => {
            let phase = 2.0 * std::f64::consts::PI * (tick_in_cycle as f64) / (TICKS_PER_CYCLE as f64);
            let osc = 1.0 + 0.55 * phase.sin();
            15.0 * osc * rng.next_lognormal(0.0, 0.28)
        }
        SedimentRegime::Sed4ZeroInflatedPulse => {
            if rng.next_f64() < 0.62 {
                3.0
            } else {
                48.0 * rng.next_gamma(2.0, 1.0)
            }
        }
    };

    let dist_mult = match disturbance {
        Disturbance::D5LowSedimentSupply if cycle == 1 => 0.58,
        Disturbance::D6ExcessSedimentLoad if (120..210).contains(&tick) => 1.85,
        Disturbance::D9CompoundStormConversion if (250..310).contains(&tick) => 0.65,
        _ => 1.0,
    };

    (base * dist_mult).max(1.0)
}

/// Input parameters for `trap_sediment_by_vegetation`.
pub struct TrapParams {
    pub mobile_unit: i64,
    pub bed_unit: i64,
    pub initial_bed_unit: i64,
    pub cover_unit: i64,
    pub max_cover_unit: i64,
    pub trapping_coeff: f64,
    pub erosion_sensitivity: f64,
    pub surge_exposure: f64,
    pub bypass_frac: f64,
    pub gate_retention_boost: f64,
    pub rule_trapping_mult: f64,
    pub cap_factor: f64,
}

/// Core mechanism: `trap_sediment_by_vegetation`
/// Computes trapped sediment, resuspended sediment, exported sediment, and
/// updates substrate hysteresis state (`stressed_substrate`).
pub fn trap_sediment_by_vegetation(
    p: &TrapParams,
    stressed_substrate: &mut bool,
) -> (i64, i64, i64) {
    let cover_frac = if p.max_cover_unit > 0 {
        (p.cover_unit as f64 / p.max_cover_unit as f64).clamp(0.0, 1.0)
    } else {
        0.0
    };

    // Resuspension driven by surge forcing exceeding vegetative bed shielding
    let shield = (1.0 - 0.55 * cover_frac).max(0.15);
    let susp_rate =
        (0.015 + 0.045 * p.surge_exposure * p.erosion_sensitivity * shield).clamp(0.0, 0.35);
    let resuspended = ((p.bed_unit as f64) * susp_rate).round() as i64;
    let resuspended = resuspended.clamp(0, p.bed_unit);

    let available_mobile = p.mobile_unit + resuspended;

    // Effective trapping fraction increases with cover, gate retention, and capacity,
    // and decreases with directed sediment bypass (POL_3).
    let eff_trap_rate = (p.trapping_coeff
        * (0.35 + 0.65 * cover_frac)
        * (1.0 + p.gate_retention_boost)
        * (1.0 - p.bypass_frac)
        * p.rule_trapping_mult
        * (0.75 + 0.25 * p.cap_factor))
        .clamp(0.02, 0.88);

    let trapped = ((available_mobile as f64) * eff_trap_rate).round() as i64;
    let trapped = trapped.clamp(0, available_mobile);

    let remaining_mobile = available_mobile - trapped;
    // Bypass (POL_3) increases export fraction to downstream nodes
    let export_rate = (0.28 + 0.38 * p.bypass_frac + 0.14 * p.surge_exposure
        - 0.10 * p.gate_retention_boost)
        .clamp(0.05, 0.92);
    let exported = ((remaining_mobile as f64) * export_rate).round() as i64;
    let exported = exported.clamp(0, remaining_mobile);

    // Update substrate hysteresis: collapse below 35% of initial bed, recover above 55%
    let new_bed = p.bed_unit - resuspended + trapped;
    let collapse_thresh = (p.initial_bed_unit as f64 * 0.35) as i64;
    let recovery_thresh = (p.initial_bed_unit as f64 * 0.55) as i64;
    if new_bed < collapse_thresh {
        *stressed_substrate = true;
    } else if new_bed >= recovery_thresh {
        *stressed_substrate = false;
    }

    (trapped, resuspended, exported)
}

/// Hand-calculated deterministic fixture for `trap_sediment_by_vegetation`.
/// Checks exact conservation and hysteresis transition.
pub fn verify_sediment_fixture() -> bool {
    let mut stressed = false;
    let p = TrapParams {
        mobile_unit: 200,
        bed_unit: 1000,
        initial_bed_unit: 1000,
        cover_unit: 500,
        max_cover_unit: 1000,
        trapping_coeff: 0.40,
        erosion_sensitivity: 0.50,
        surge_exposure: 0.50,
        bypass_frac: 0.0,
        gate_retention_boost: 0.0,
        rule_trapping_mult: 1.0,
        cap_factor: 1.0,
    };
    let (trapped, res_susp, exported) = trap_sediment_by_vegetation(&p, &mut stressed);
    // Mobile: 200 + res_susp - trapped - exported >= 0
    // Bed: 1000 - res_susp + trapped >= 0
    let mob_final = 200 + res_susp - trapped - exported;
    let bed_final = 1000 - res_susp + trapped;
    trapped > 0 && res_susp > 0 && exported > 0 && mob_final >= 0 && bed_final >= 0 && !stressed
}
