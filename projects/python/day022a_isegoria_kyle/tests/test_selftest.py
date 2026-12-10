"""Single consolidated selftest for Isegoria (day022a, Q27 Kyle 1985)."""

from __future__ import annotations

import os

os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"

import math
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from isegoria.eval import SE_FLOOR, evaluate_criterion
from isegoria.grid import DEFAULT_SEED, compute_grid_checksum, run_grid
from isegoria.kyle_closed import solve_kyle_closed
from isegoria.kyle_independent import solve_kyle_independent
from isegoria.kyle_mc import simulate_kyle_mc
from isegoria.kyle_recursion import solve_kyle_recursion
from isegoria.rng import fmt_float, fnv1a_64_bytes, make_rng


def test_selftest() -> None:
    # 1. PCG64 PRNG determinism & FNV-1a / formatter checks
    r1 = make_rng(DEFAULT_SEED, 3, 1, "test")
    r2 = make_rng(DEFAULT_SEED, 3, 1, "test")
    assert np.array_equal(r1.standard_normal(16), r2.standard_normal(16))
    assert fnv1a_64_bytes(b"foobar") == "85944171f73967e8"
    assert fmt_float(1.25, 4) == "1.2500"

    # 2. N=1 closed-form vs backward recursion vs independent solver (A1)
    for s0, su in ((0.25, 0.5), (1.0, 1.0), (4.0, 2.0)):
        cl = solve_kyle_closed(s0, su)
        rec = solve_kyle_recursion(1, s0, su)
        ind = solve_kyle_independent(1, s0, su)
        assert abs(rec.betas[0] - cl.beta) <= 1e-10
        assert abs(rec.lambdas[0] - cl.lam) <= 1e-10
        assert abs(rec.expected_profit - cl.expected_profit) <= 1e-10
        assert abs(rec.sigmas[-1] - cl.sigma1) <= 1e-10
        assert abs(ind.lambdas[0] - cl.lam) <= 1e-10
        assert abs(ind.betas[0] - cl.beta) <= 1e-10

    # 3. Multi-auction (N=4) recursion vs independent + SOC > 0 + scale invariance (A3, A4)
    r_base = solve_kyle_recursion(4, 1.0, 1.0)
    i_base = solve_kyle_independent(4, 1.0, 1.0)
    assert r_base.soc_min > 0.0
    assert np.max(np.abs(r_base.lambdas - i_base.lambdas)) <= 1e-8
    assert np.max(np.abs(r_base.betas - i_base.betas)) <= 1e-8

    r_scaled = solve_kyle_recursion(4, 4.0, 0.5)
    assert np.max(np.abs(r_scaled.lambdas * 0.5 / math.sqrt(4.0) - r_base.lambdas)) <= 1e-10
    assert np.max(np.abs(r_scaled.sigmas / 4.0 - r_base.sigmas)) <= 1e-10

    # 4. Small-R MC N=1 & bit-identical zero-label placebo vs control (QNT-05)
    mc_ctrl = simulate_kyle_mc(1, 1.0, 1.0, r_base.lambdas[:1], r_base.betas[:1], 40, DEFAULT_SEED, 0, placebo=False)
    mc_zero = simulate_kyle_mc(
        1, 1.0, 1.0, r_base.lambdas[:1], r_base.betas[:1], 40, DEFAULT_SEED, 0, placebo=True, zero_signal_identical=True
    )
    assert mc_ctrl.mean_insider_profit == mc_zero.mean_insider_profit
    assert mc_ctrl.var_p_final == mc_zero.var_p_final

    # 5. Vacuous (hampa) 3-trigger detector checks (QNT-14)
    flags: list[dict[str, str]] = []
    assert evaluate_criterion(True, False, True, 1e-13, SE_FLOOR, 2.0, 0.5, "T1", flags) == "hampa"
    assert evaluate_criterion(True, False, True, 1e-3, SE_FLOOR, 1500.0, 0.5, "T2", flags) == "hampa"
    assert evaluate_criterion(True, False, True, 1e-3, SE_FLOOR, 2.0, 60.0, "T3", flags) == "hampa"
    assert len(flags) == 3

    # 6. Multi-worker parity (1 vs 4 workers on small grid)
    ck1 = compute_grid_checksum(run_grid(small_mode=True, workers=1, seed=DEFAULT_SEED))
    ck4 = compute_grid_checksum(run_grid(small_mode=True, workers=4, seed=DEFAULT_SEED))
    assert ck1 == ck4
