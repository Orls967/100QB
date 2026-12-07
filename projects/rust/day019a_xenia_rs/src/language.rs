//! Mekanisme kemajuan bahasa (`L0`–`L5`) dan penempatan sekolah (`progress_language_and_schooling`).

use crate::scenarios::{Disruption, ScenarioParams};

#[derive(Clone, Copy, Debug)]
pub struct LanguageState {
    pub language_progress_unit: f64,
    pub school_enrolled_ratio_sum: f64,
    pub interpreter_utilization_sum: f64,
    pub active_learners: f64,
}

impl LanguageState {
    pub fn new(initial_learners: f64) -> Self {
        Self {
            language_progress_unit: 0.0,
            school_enrolled_ratio_sum: 0.0,
            interpreter_utilization_sum: 0.0,
            active_learners: initial_learners,
        }
    }
}

pub fn progress_language_and_schooling(
    state: &mut LanguageState,
    params: &ScenarioParams,
    tick: usize,
    placed_households: i64,
    sponsor_support_factor: f64,
    volunteer_contention: f64,
    noise_factor: f64,
) {
    let support = params.language_support_factor(tick);
    let cap_mult = params.capacity_multiplier();

    // Jam belajar bahasa tergantung kebijakan:
    // POL_2: kelas bahasa intensif; POL_5: jalur kerja cepat (mengurangi jam bahasa);
    // POL_8: paket POL_2 + POL_7 dengan anggaran bersama.
    let policy_study_mult = match params.policy {
        2 => 1.34,
        5 => 0.74,
        7 => 1.07,
        8 => 1.24,
        1 => 1.04,
        3 => 0.94,
        _ => 1.00,
    };

    let school_overcrowd = match params.disruption {
        Disruption::D5SchoolOvercrowding if (210..420).contains(&tick) => 0.62,
        Disruption::D8TransportDisruption if (360..390).contains(&tick) => 0.78,
        _ => 1.00,
    };

    let cohort = (state.active_learners + (placed_households as f64) * 0.25).clamp(10.0, 600.0);
    let effective_hours =
        1.15 * support * cap_mult * policy_study_mult * sponsor_support_factor * volunteer_contention * noise_factor;
    let tick_gain = (cohort * 0.014 * effective_hours).clamp(0.02, 24.0);
    state.language_progress_unit += tick_gain;

    let enroll_ratio = (0.72 * cap_mult * support.sqrt() * school_overcrowd).clamp(0.25, 0.99);
    state.school_enrolled_ratio_sum += enroll_ratio;

    let interp_util = (cohort / (120.0 * support * cap_mult).max(1.0)).clamp(0.10, 1.0);
    state.interpreter_utilization_sum += interp_util;

    // Pembelajar baru masuk & lulus secara bertahap
    state.active_learners = (cohort * 0.96 + (placed_households as f64) * 0.18).clamp(12.0, 500.0);
}
