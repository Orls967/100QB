"""Single consolidated selftest for Phronesis (day021k, Q07)."""

from __future__ import annotations

import os

os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from phronesis.eval import SE_FLOOR, evaluate_criterion
from phronesis.grid import compute_grid_checksum, run_grid
from phronesis.pde import bermudan_pde, bs_price
from phronesis.rng import make_rng


def test_selftest() -> None:
    # 1. PCG64 determinism
    r1 = make_rng(2026121011, 1, 2, "test")
    r2 = make_rng(2026121011, 1, 2, "test")
    assert (r1.standard_normal(16) == r2.standard_normal(16)).all()

    # 2. PDE M=1 vs Black-Scholes Put & Placebo Call PDE vs BS Call
    pde_m1 = bermudan_pde(36.0, 40.0, 0.06, 0.20, 1.0, 1, is_call=False, nx=801, n_sub=32)
    bs_p = bs_price(36.0, 40.0, 0.06, 0.20, 1.0, is_call=False)
    assert abs(pde_m1 - bs_p) <= 5e-4

    pde_call = bermudan_pde(40.0, 40.0, 0.06, 0.20, 1.0, 10, is_call=True, nx=801, n_sub=32)
    bs_c = bs_price(40.0, 40.0, 0.06, 0.20, 1.0, is_call=True)
    assert abs(pde_call - bs_c) <= 1e-3

    # 3. PDE grid convergence (nx=801 vs nx=1601)
    v_med = bermudan_pde(36.0, 40.0, 0.06, 0.20, 1.0, 10, is_call=False, nx=801, n_sub=32)
    v_fine = bermudan_pde(36.0, 40.0, 0.06, 0.20, 1.0, 10, is_call=False, nx=1601, n_sub=64)
    assert abs(v_med - v_fine) <= 1e-3
    assert v_fine > bs_p

    # 4. Vacuous (hampa) detector checks (QNT-14)
    flags: list[dict[str, str]] = []
    assert evaluate_criterion(True, False, True, 1e-13, SE_FLOOR, 5.0, 1.0, "T1", flags) == "hampa"
    assert evaluate_criterion(True, False, True, 1e-3, SE_FLOOR, 1500.0, 1.0, "T2", flags) == "hampa"
    assert evaluate_criterion(True, False, True, 1e-3, SE_FLOOR, 5.0, 60.0, "T3", flags) == "hampa"
    assert len(flags) == 3

    # 5. Multi-worker parity (1 vs 4 workers on small grid)
    ck1 = compute_grid_checksum(run_grid(small_mode=True, workers=1))
    ck4 = compute_grid_checksum(run_grid(small_mode=True, workers=4))
    assert ck1 == ck4
