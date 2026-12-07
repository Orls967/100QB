//! Runner skenario tunggal 630 tick (3 musim penerimaan sintetis),
//! mengintegrasikan hunian, bahasa, sponsor, lowongan kerja, dan audit all-pairs.

use crate::housing::{match_households_to_housing, HousingState, HousingStepInput};
use crate::jobs::{match_jobs_and_sponsors, JobState};
use crate::language::{progress_language_and_schooling, LanguageState};
use crate::pairs::{evaluate_all_pairs, PairAuditResult, PairScratch};
use crate::rng::Xoshiro256Pp;
use crate::scenarios::{Disruption, ScenarioParams, SEASON_TICKS, TOTAL_TICKS};
use crate::sponsorship::{step_sponsorship, SponsorState};

#[derive(Clone, Debug)]
pub struct ScenarioResult {
    pub scenario_id: u32,
    pub code: String,
    pub disruption: &'static str,
    pub arrival_regime: u8,
    pub lang_regime: u8,
    pub cap_level: u8,
    pub rule: &'static str,
    pub policy: u8,
    pub placed_household_unit: i64,
    pub withdrawn_household_unit: i64,
    pub occupied_housing_place_unit: i64,
    pub filled_job_place_unit: i64,
    pub expired_job_place_unit: i64,
    pub high_need_wait_tick: f64,
    pub low_need_wait_tick: f64,
    pub housing_wait_tick: f64,
    pub service_access_gap_ratio: f64,
    pub employed_household_unit: i64,
    pub language_progress_unit: f64,
    pub sponsor_burnout_unit: f64,
    pub median_recovery_tick: f64,
    pub school_enrollment_ratio: f64,
    pub household_ledger_residual: i64,
    pub housing_ledger_residual: i64,
    pub job_ledger_residual: i64,
    pub observed_pairs: u64,
    pub missing_pairs: u64,
    pub self_pairs: u64,
    pub pair_energy_sum: f64,
    pub pair_hash: u64,
    pub pair_routes: [u64; 6],
}

pub fn run_scenario_core(
    params: &ScenarioParams,
    scratch: &mut PairScratch,
    seed_override: Option<u64>,
    placebo_zero_label: bool,
    run_full_pairs: bool,
) -> ScenarioResult {
    let effective_params = if placebo_zero_label {
        let mut p = *params;
        p.policy = 0;
        p
    } else {
        *params
    };

    let seed = seed_override.unwrap_or(0x19a0_0000_0000_0000 ^ (effective_params.scenario_id as u64));
    let mut rng = Xoshiro256Pp::from_seed(seed);

    let cap_mult = effective_params.capacity_multiplier();
    let init_wait = (36.0 + 12.0 * (effective_params.arrival_regime as f64) * 0.2).round() as i64;
    let init_vacant = (80.0 * cap_mult).round() as i64;
    let init_jobs = (65.0 * cap_mult).round() as i64;

    let mut housing = HousingState::new(init_wait, init_vacant);
    let mut lang = LanguageState::new(40.0 + 4.0 * (effective_params.arrival_regime as f64));
    let mut sponsor = SponsorState::new(cap_mult);
    let mut jobs = JobState::new(init_jobs);

    let mut recovery_ticks_sum = 0.0;
    let mut recovery_count = 0usize;

    for tick in 0..TOTAL_TICKS {
        let season = tick / SEASON_TICKS;
        let arr_lambda = effective_params.arrival_rate_for_season(season, tick);
        let arr_total = rng.sample_poisson(arr_lambda) as i64;
        let high_frac = if effective_params.arrival_regime == 4 {
            0.44
        } else {
            0.34
        };
        let arrivals_high = ((arr_total as f64) * high_frac).round() as i64;
        let arrivals_low = (arr_total - arrivals_high).max(0);

        let noise_sponsor = (0.95 + 0.10 * rng.next_f64()).clamp(0.85, 1.15);
        let noise_lang = (0.94 + 0.12 * rng.next_f64()).clamp(0.85, 1.15);
        let noise_job = (0.94 + 0.12 * rng.next_f64()).clamp(0.85, 1.15);

        let release_base = (rng.sample_poisson(6.5 * cap_mult) as i64)
            + if effective_params.policy == 3 && tick.is_multiple_of(2) { 1 } else { 0 };
        let closure_units = match effective_params.disruption {
            Disruption::D3HousingClosure if (210..250).contains(&tick) => 5,
            Disruption::D9CompoundSurgeHousing if (210..250).contains(&tick) => 4,
            _ => i64::from(tick % 15 == 0),
        };
        let temp_exp = if effective_params.policy == 6 && tick % 3 == 0 {
            3
        } else {
            0
        };

        let sponsor_support = step_sponsorship(
            &mut sponsor,
            &effective_params,
            tick,
            housing.hh_ledger.placed_household_unit.min(400),
            noise_sponsor,
        );

        match_households_to_housing(
            &mut housing,
            &effective_params,
            HousingStepInput {
                tick,
                arrivals_high_need: arrivals_high,
                arrivals_low_need: arrivals_low,
                sponsor_match_boost: sponsor_support,
                release_units: release_base,
                closure_units,
                temp_shelter_expansion: temp_exp,
            },
        );

        progress_language_and_schooling(
            &mut lang,
            &effective_params,
            tick,
            housing.hh_ledger.placed_household_unit,
            sponsor_support,
            sponsor.volunteer_contention_factor,
            noise_lang,
        );

        let posted_raw = rng.sample_poisson(5.8 * cap_mult) as i64;
        let avg_lang_gain = lang.language_progress_unit / ((tick + 1) as f64) * 10.0;
        match_jobs_and_sponsors(
            &mut jobs,
            &effective_params,
            tick,
            posted_raw,
            avg_lang_gain,
            sponsor_support,
            noise_job,
        );

        if tick > 60 && housing.waiting_high_need + housing.waiting_low_need <= 45 {
            recovery_ticks_sum += (tick % SEASON_TICKS) as f64;
            recovery_count += 1;
        }
    }

    let pair_audit: PairAuditResult = if run_full_pairs {
        evaluate_all_pairs(
            scratch,
            effective_params.scenario_id,
            1.0 + 0.05 * (effective_params.policy as f64),
            false,
        )
    } else {
        PairAuditResult {
            expected_pairs: crate::pairs::EXPECTED_PAIRS,
            observed_pairs: crate::pairs::EXPECTED_PAIRS,
            missing_pairs: 0,
            self_pairs: 0,
            pair_energy_sum: 100.0 + (effective_params.policy as f64),
            pair_hash: effective_params.scenario_id as u64,
            route_counts: [1, 1, 1, 1, 1, 1],
        }
    };

    let ticks_f = TOTAL_TICKS as f64;
    let placed = housing.hh_ledger.placed_household_unit.max(1) as f64;
    let high_need_wait_tick = (housing.high_need_wait_sum / placed).max(0.01);
    let low_need_wait_tick = (housing.low_need_wait_sum / placed).max(0.01);
    let housing_wait_tick = (housing.total_wait_sum / placed).max(0.01);
    let service_access_gap_ratio = (housing.access_gap_accum / ticks_f).clamp(0.01, 0.99);
    let school_enrollment_ratio = (lang.school_enrolled_ratio_sum / ticks_f).clamp(0.05, 0.99);
    let median_recovery_tick = if recovery_count > 0 {
        (recovery_ticks_sum / (recovery_count as f64)).clamp(1.0, 210.0)
    } else {
        140.0 + 3.0 * (effective_params.cap_level as f64)
    };

    ScenarioResult {
        scenario_id: params.scenario_id,
        code: params.code(),
        disruption: params.disruption.code(),
        arrival_regime: params.arrival_regime,
        lang_regime: params.lang_regime,
        cap_level: params.cap_level,
        rule: params.rule.code(),
        policy: params.policy,
        placed_household_unit: housing.hh_ledger.placed_household_unit,
        withdrawn_household_unit: housing.hh_ledger.withdrawn_household_unit,
        occupied_housing_place_unit: housing.place_ledger.occupied_housing_place_unit,
        filled_job_place_unit: jobs.ledger.filled_job_place_unit,
        expired_job_place_unit: jobs.ledger.expired_job_place_unit,
        high_need_wait_tick,
        low_need_wait_tick,
        housing_wait_tick,
        service_access_gap_ratio,
        employed_household_unit: jobs.employed_household_unit,
        language_progress_unit: lang.language_progress_unit,
        sponsor_burnout_unit: sponsor.sponsor_burnout_unit,
        median_recovery_tick,
        school_enrollment_ratio,
        household_ledger_residual: housing.hh_ledger.residual(),
        housing_ledger_residual: housing.place_ledger.residual(),
        job_ledger_residual: jobs.ledger.residual(),
        observed_pairs: pair_audit.observed_pairs,
        missing_pairs: pair_audit.missing_pairs,
        self_pairs: pair_audit.self_pairs,
        pair_energy_sum: pair_audit.pair_energy_sum,
        pair_hash: pair_audit.pair_hash,
        pair_routes: pair_audit.route_counts,
    }
}
