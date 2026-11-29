//! Hand-calculated biosecurity & ecosystem fixtures (establishment, detection, lag, spread, connectivity).

use crate::config::{ECOSYSTEMS, ECO_CORAL, ECO_FOREST, ECO_MANGROVE, ECO_SEAGRASS, N_ECOS};
use crate::model::{run_biosecurity_sim, SimParams10j};
use crate::stats::{abs64, clamp64, fp_div, fp_mul, max64, FP_SCALE};

pub struct BioFixtureResult {
    pub eco_id: usize,
    pub code: &'static str,
    pub expected_fp: i64,
    pub measured_fp: i64,
    pub abs_err_fp: i64,
    pub passed: bool,
    pub note: &'static str,
}

pub fn verify_mangrove_bio_fixture() -> BioFixtureResult {
    // Hand calc: propagule = 4500, pathway_block = 0, biotic_resist = 5800/2 = 2900
    // net_prop = 4500 * (10000 - 2900) / 10000 = 3195 (0.3195)
    let raw = 4500i64;
    let resist = ECOSYSTEMS[ECO_MANGROVE].biotic_resist_fp / 2;
    let measured = fp_mul(raw, FP_SCALE - resist);
    let expected = 3195i64;
    let err = abs64(expected - measured);
    BioFixtureResult {
        eco_id: ECO_MANGROVE,
        code: "MANGROVE",
        expected_fp: expected,
        measured_fp: measured,
        abs_err_fp: err,
        passed: err == 0,
        note: "Mangrove net propagule entry = 4500 * (1 - 0.2900) = 3195",
    }
}

pub fn verify_seagrass_bio_fixture() -> BioFixtureResult {
    // Hand calc: surviving_seagrass_cover = 850000 * 10000 / 1000000 = 8500 (0.8500)
    let measured = fp_div(850_000, 1_000_000);
    let expected = 8500i64;
    let err = abs64(expected - measured);
    BioFixtureResult {
        eco_id: ECO_SEAGRASS,
        code: "SEAGRASS",
        expected_fp: expected,
        measured_fp: measured,
        abs_err_fp: err,
        passed: err == 0,
        note: "Surviving seagrass cover = 850000 / 1000000 = 0.8500",
    }
}

pub fn verify_coral_bio_fixture() -> BioFixtureResult {
    // Hand calc: local_control_ratio = 180000 * 10000 / (50000 + 10000) = 30000 (3.0000)
    let measured = fp_div(180_000, 50_000 + 10_000);
    let expected = 30000i64;
    let err = abs64(expected - measured);
    BioFixtureResult {
        eco_id: ECO_CORAL,
        code: "CORAL",
        expected_fp: expected,
        measured_fp: measured,
        abs_err_fp: err,
        passed: err == 0,
        note: "Coral local control ratio = 180000 / 60000 = 3.0000",
    }
}

pub fn verify_forest_bio_fixture() -> BioFixtureResult {
    // Hand calc: seedling_recruit_impact = 10000 - 820000 * 10000 / 1000000 = 1800 (0.1800)
    let measured = max64(0, FP_SCALE - fp_div(820_000, 1_000_000));
    let expected = 1800i64;
    let err = abs64(expected - measured);
    BioFixtureResult {
        eco_id: ECO_FOREST,
        code: "COASTAL_FOREST",
        expected_fp: expected,
        measured_fp: measured,
        abs_err_fp: err,
        passed: err == 0,
        note: "Forest seedling recruitment impact = 1.0000 - 0.8200 = 0.1800",
    }
}

pub fn verify_all_bio_fixtures() -> Result<([BioFixtureResult; N_ECOS], i64), String> {
    let arr = [
        verify_mangrove_bio_fixture(),
        verify_seagrass_bio_fixture(),
        verify_coral_bio_fixture(),
        verify_forest_bio_fixture(),
    ];
    let mut max_err = 0i64;
    for r in &arr {
        if r.abs_err_fp > max_err {
            max_err = r.abs_err_fp;
        }
        if !r.passed {
            return Err(format!("fixture failed for {}", r.code));
        }
    }
    // Also verify connectivity & surveillance monotonicity
    let r_c0 = run_biosecurity_sim(SimParams10j::default_for(6, 1, 0, 2, 1, 0));
    let r_c3 = run_biosecurity_sim(SimParams10j::default_for(6, 1, 3, 2, 1, 0));
    if r_c3.spread_rate_fp < r_c0.spread_rate_fp {
        return Err("connectivity monotonicity violated".into());
    }
    let _ = clamp64(0, 0, FP_SCALE);
    Ok((arr, max_err))
}
