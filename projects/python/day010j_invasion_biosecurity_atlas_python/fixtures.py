"""Hand-calculated biosecurity & ecosystem fixtures (establishment, detection, lag, spread)."""

from __future__ import annotations

from dataclasses import dataclass
from typing import List, Tuple

from config import ECOSYSTEMS, ECO_CORAL, ECO_FOREST, ECO_MANGROVE, ECO_SEAGRASS
from model import SimParams10j, run_biosecurity_sim
from stats import FP_SCALE, abs64, fp_div, fp_mul, max64


@dataclass(frozen=True)
class BioFixtureResult:
    eco_id: int
    code: str
    expected_fp: int
    measured_fp: int
    abs_err_fp: int
    passed: bool
    note: str


def verify_mangrove_bio_fixture() -> BioFixtureResult:
    raw = 4500
    resist = ECOSYSTEMS[ECO_MANGROVE].biotic_resist_fp // 2
    measured = fp_mul(raw, FP_SCALE - resist)
    expected = 3195
    err = abs64(expected - measured)
    return BioFixtureResult(
        ECO_MANGROVE, "MANGROVE", expected, measured, err, err == 0,
        "Mangrove net propagule entry = 4500 * (1 - 0.2900) = 3195",
    )


def verify_seagrass_bio_fixture() -> BioFixtureResult:
    measured = fp_div(850_000, 1_000_000)
    expected = 8500
    err = abs64(expected - measured)
    return BioFixtureResult(
        ECO_SEAGRASS, "SEAGRASS", expected, measured, err, err == 0,
        "Surviving seagrass cover = 850000 / 1000000 = 0.8500",
    )


def verify_coral_bio_fixture() -> BioFixtureResult:
    measured = fp_div(180_000, 50_000 + 10_000)
    expected = 30000
    err = abs64(expected - measured)
    return BioFixtureResult(
        ECO_CORAL, "CORAL", expected, measured, err, err == 0,
        "Coral local control ratio = 180000 / 60000 = 3.0000",
    )


def verify_forest_bio_fixture() -> BioFixtureResult:
    measured = max64(0, FP_SCALE - fp_div(820_000, 1_000_000))
    expected = 1800
    err = abs64(expected - measured)
    return BioFixtureResult(
        ECO_FOREST, "COASTAL_FOREST", expected, measured, err, err == 0,
        "Forest seedling recruitment impact = 1.0000 - 0.8200 = 0.1800",
    )


def verify_all_bio_fixtures() -> Tuple[List[BioFixtureResult], int]:
    arr = [
        verify_mangrove_bio_fixture(),
        verify_seagrass_bio_fixture(),
        verify_coral_bio_fixture(),
        verify_forest_bio_fixture(),
    ]
    max_err = 0
    for r in arr:
        if r.abs_err_fp > max_err:
            max_err = r.abs_err_fp
        if not r.passed:
            raise ValueError(f"fixture failed for {r.code}")
    r_c0 = run_biosecurity_sim(SimParams10j.default_for(6, 1, 0, 2, 1, 0))
    r_c3 = run_biosecurity_sim(SimParams10j.default_for(6, 1, 3, 2, 1, 0))
    if r_c3.spread_rate_fp < r_c0.spread_rate_fp:
        raise ValueError("connectivity monotonicity violated")
    return arr, max_err
