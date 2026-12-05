//! Crop rotation (Cereal, Legume, Fallow), atmospheric N fixation, monoculture penalty,
//! and lagged cover crop establishment (`rotate_crops_and_fix_nitrogen`).

use crate::scenarios::FarmDisturbance;

pub const COVER_CROP_LAG_TICKS: usize = 60;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum CropPhase {
    Cereal = 0,
    Legume = 1,
    Fallow = 2,
}

pub struct RotationParams {
    pub soil_n: i64,
    pub fixation_potential: f64,
    pub uptake_coeff: f64,
    pub legume_mandate_boost: f64,
    pub cash_crop_penalty: f64,
    pub cover_crop_boost: f64,
    pub shared_land_budget_cap: f64,
    pub rule_uptake_mult: f64,
    pub rule_rotation_mult: f64,
    pub disturbance: FarmDisturbance,
    pub drought_active: bool,
    pub tick: usize,
    pub district_id: usize,
}

pub struct RotationOutcome {
    pub fixed_n: i64,
    pub crop_offtake_n: i64,
    pub active_cover_frac: f64,
    pub is_monoculture: bool,
    pub rotation_complement_score: f64,
}

/// Core mechanism: `rotate_crops_and_fix_nitrogen`
/// Shifts crop phase across cycles, computes legume N fixation, monoculture offtake penalty,
/// and 60-tick lagged cover-crop establishment.
pub fn rotate_crops_and_fix_nitrogen(
    p: &RotationParams,
    phase: &mut CropPhase,
    monoculture_streak: &mut u16,
    cover_lag_queue: &mut [f64; COVER_CROP_LAG_TICKS],
) -> RotationOutcome {
    let rotation_break = (p.disturbance == FarmDisturbance::D7RotationBreak
        && (3..=5).contains(&p.district_id)
        && (180..225).contains(&p.tick))
        || (p.disturbance == FarmDisturbance::D9CompoundRainShortageBreak
            && (2..=4).contains(&p.district_id)
            && (240..285).contains(&p.tick));

    if rotation_break {
        *phase = CropPhase::Cereal;
    } else if p.tick.is_multiple_of(70) {
        // Rotate every 70 ticks unless mandated toward legume
        *phase = match *phase {
            CropPhase::Cereal => {
                if p.legume_mandate_boost > 0.15 || (p.tick / 70).is_multiple_of(2) {
                    CropPhase::Legume
                } else {
                    CropPhase::Cereal
                }
            }
            CropPhase::Legume => CropPhase::Fallow,
            CropPhase::Fallow => CropPhase::Cereal,
        };
    }

    if *phase == CropPhase::Cereal {
        *monoculture_streak = monoculture_streak.saturating_add(1);
    } else {
        *monoculture_streak = 0;
    }
    let is_monoculture = *monoculture_streak > 90;

    // Cover crop establishment with 60-tick lag and shared land budget cap (POL_8)
    let slot = p.tick % COVER_CROP_LAG_TICKS;
    let matured_cover = cover_lag_queue[slot];
    let new_cover_seed = (0.14 + p.cover_crop_boost * 0.72) * p.shared_land_budget_cap;
    cover_lag_queue[slot] = new_cover_seed.clamp(0.05, 0.95);
    let active_cover_frac = matured_cover.clamp(0.05, 0.95);

    let drought_mult = if p.drought_active { 0.60 } else { 1.0 };
    let fixed_n = match *phase {
        CropPhase::Legume => {
            let base = 24.0 * p.fixation_potential * (1.0 + p.legume_mandate_boost) * p.rule_rotation_mult;
            (base * drought_mult * (1.0 + 0.12 * active_cover_frac)).round() as i64
        }
        CropPhase::Fallow => (4.0 * p.fixation_potential * drought_mult).round() as i64,
        CropPhase::Cereal => 0,
    };

    let mono_mult = if is_monoculture { 1.28 } else { 1.0 };
    let cash_mult = (1.0 - p.cash_crop_penalty).clamp(0.5, 1.0);
    let phase_offtake_mult = match *phase {
        CropPhase::Cereal => 1.0,
        CropPhase::Legume => 0.45,
        CropPhase::Fallow => 0.10,
    };
    let offtake_rate = (p.uptake_coeff * 0.032 * phase_offtake_mult * mono_mult * cash_mult * p.rule_uptake_mult * drought_mult)
        .clamp(0.002, 0.16);
    let crop_offtake_n = ((p.soil_n as f64) * offtake_rate).round() as i64;
    let crop_offtake_n = crop_offtake_n.clamp(0, p.soil_n);

    let comp_score = if *phase == CropPhase::Legume {
        (0.75 + 0.25 * p.legume_mandate_boost + 0.15 * active_cover_frac).clamp(0.0, 1.2)
    } else if is_monoculture {
        0.15
    } else {
        0.48 + 0.22 * active_cover_frac
    };

    RotationOutcome {
        fixed_n: fixed_n.max(0),
        crop_offtake_n,
        active_cover_frac,
        is_monoculture,
        rotation_complement_score: comp_score,
    }
}

/// Hand-calculated deterministic fixture for `rotate_crops_and_fix_nitrogen`.
pub fn verify_rotation_fixture() -> bool {
    let mut phase = CropPhase::Legume;
    let mut streak = 0u16;
    let mut cover_q = [0.10f64; COVER_CROP_LAG_TICKS];
    let mut p = RotationParams {
        soil_n: 800,
        fixation_potential: 0.75,
        uptake_coeff: 0.30,
        legume_mandate_boost: 0.48,
        cash_crop_penalty: 0.16,
        cover_crop_boost: 0.55,
        shared_land_budget_cap: 1.0,
        rule_uptake_mult: 1.0,
        rule_rotation_mult: 1.0,
        disturbance: FarmDisturbance::D0Nominal,
        drought_active: false,
        tick: 1,
        district_id: 2,
    };
    let out1 = rotate_crops_and_fix_nitrogen(&p, &mut phase, &mut streak, &mut cover_q);
    p.tick = 61;
    let out61 = rotate_crops_and_fix_nitrogen(&p, &mut phase, &mut streak, &mut cover_q);
    out1.fixed_n > 0 && out61.active_cover_frac > out1.active_cover_frac
}
