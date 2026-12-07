//! Mekanisme pasar kerja (`match_jobs_and_sponsors`) dan neraca independen
//! untuk lowongan kerja (`job-place-unit`).

use crate::scenarios::{Disruption, ScenarioParams};

#[derive(Clone, Copy, Debug, Default)]
pub struct JobLedger {
    pub initial_open_job_place_unit: i64,
    pub posted_job_place_unit: i64,
    pub filled_job_place_unit: i64,
    pub expired_job_place_unit: i64,
    pub final_open_job_place_unit: i64,
}

impl JobLedger {
    pub fn residual(&self) -> i64 {
        (self.initial_open_job_place_unit + self.posted_job_place_unit)
            - (self.filled_job_place_unit
                + self.expired_job_place_unit
                + self.final_open_job_place_unit)
    }
}

#[derive(Clone, Copy, Debug)]
pub struct JobState {
    pub open_jobs: i64,
    pub employed_household_unit: i64,
    pub ledger: JobLedger,
}

impl JobState {
    pub fn new(initial_open_jobs: i64) -> Self {
        Self {
            open_jobs: initial_open_jobs,
            employed_household_unit: 0,
            ledger: JobLedger {
                initial_open_job_place_unit: initial_open_jobs,
                final_open_job_place_unit: initial_open_jobs,
                ..Default::default()
            },
        }
    }
}

pub fn match_jobs_and_sponsors(
    state: &mut JobState,
    params: &ScenarioParams,
    tick: usize,
    posted_raw: i64,
    avg_language_gain: f64,
    sponsor_support: f64,
    noise_factor: f64,
) {
    let downturn = match params.disruption {
        Disruption::D4JobDownturn if (210..420).contains(&tick) => 0.58,
        Disruption::D6FundingCut if (210..420).contains(&tick) => 0.80,
        _ => 1.00,
    };
    let fast_track_post = if params.policy == 5 && tick.is_multiple_of(2) { 1 } else { 0 };
    let posted = ((posted_raw.max(0) as f64) * downturn).round() as i64 + fast_track_post;
    state.open_jobs += posted;
    state.ledger.posted_job_place_unit += posted;

    let transport_penalty = match params.disruption {
        Disruption::D8TransportDisruption if (360..390).contains(&tick) => 0.72,
        _ => 1.00,
    };

    // Kebijakan POL_5 jalur kerja cepat menaikkan pencocokan awal; POL_2 menunda pencarian kerja awal
    let policy_job_mult = match params.policy {
        5 => 1.28,
        2 => 0.88,
        8 => 0.96,
        1 => 1.06,
        _ => 1.00,
    };

    let lang_factor = (0.65 + (avg_language_gain / 180.0).min(0.55)).clamp(0.50, 1.25);
    let fill_frac = (0.34 * lang_factor * sponsor_support * transport_penalty * policy_job_mult * noise_factor)
        .clamp(0.05, 0.85);
    let filled = ((state.open_jobs as f64) * fill_frac).round() as i64;
    let filled_clamped = filled.clamp(0, state.open_jobs);

    state.open_jobs -= filled_clamped;
    state.employed_household_unit += filled_clamped;
    state.ledger.filled_job_place_unit += filled_clamped;

    // Lowongan yang tidak terisi kedaluwarsa secara independen
    let expired = (state.open_jobs / 12).min(state.open_jobs);
    state.open_jobs -= expired;
    state.ledger.expired_job_place_unit += expired;
    state.ledger.final_open_job_place_unit = state.open_jobs;
}
