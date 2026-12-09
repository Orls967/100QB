"""Single pytest function for Metis (day021f) per PY-04 / QNT-08."""

from __future__ import annotations

import os

os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"

import math
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

import numpy as np

from metis.analytic import digital_call_bs, placebo_smooth, vanilla_call_bs
from metis.eval import check_vacuous, evaluate_criterion
from metis.grid import run_pipeline, small_config
from metis.mc_lrm import mc_lrm_digital_call
from metis.pde import solve_pde, thomas_solve
from metis.rng import make_rng


def test_selftest() -> None:
    # 1. PCG64 determinism
    g1 = make_rng("selftest", 2026121041)
    g2 = make_rng("selftest", 2026121041)
    assert np.array_equal(g1.standard_normal(16), g2.standard_normal(16))

    # 2. Custom Thomas tridiagonal solver vs dense numpy.linalg.solve
    n = 25
    a = np.full(n, -0.3)
    b = np.full(n, 2.5)
    c = np.full(n, -0.4)
    a[0] = 0.0
    c[-1] = 0.0
    rhs = np.linspace(1.0, 5.0, n)
    A = np.diag(b) + np.diag(a[1:], -1) + np.diag(c[:-1], 1)
    x_thomas = thomas_solve(a, b, c, rhs)
    x_np = np.linalg.solve(A, rhs)
    assert np.max(np.abs(x_thomas - x_np)) < 1e-12

    # 3. Analytical anchors + MC+LRM independent check
    S0, K, r, sig, T = 102.0, 100.0, 0.05, 0.25, 0.50
    v_ex, d_ex, _ = digital_call_bs(S0, K, r, sig, T)
    lrm = mc_lrm_digital_call(S0, K, r, sig, T, n_paths=100_000, n_batches=10, seed_tag="st_lrm")
    assert abs(lrm["price"] - float(v_ex)) <= 3.5 * lrm["price_se"]
    assert abs(lrm["delta"] - float(d_ex)) <= 3.5 * lrm["delta_se"]

    # 4. RAN_4 vs CN_PURE oscillation damping (at lambda >= 4: nx=600, nt=12) & smooth placebo
    out_cn = solve_pde(K, r, sig, T, 600, 12, "CN_PURE", "DIG_CALL", "midpoint")
    out_r4 = solve_pde(K, r, sig, T, 600, 12, "RAN_4", "DIG_CALL", "midpoint")
    tv_cn = float(np.sum(np.abs(np.diff(out_cn["gamma"]))))
    tv_r4 = float(np.sum(np.abs(np.diff(out_r4["gamma"]))))
    assert tv_r4 < 0.25 * tv_cn

    out_plb = solve_pde(K, r, sig, T, 200, 12, "CN_PURE", "PLB_SMOOTH", "midpoint")
    v_plb_ex, _, _ = placebo_smooth(out_plb["S"], K, r, sig, T)
    assert float(np.max(np.abs(out_plb["V"] - v_plb_ex))) < 5e-4

    # 5. Vacuousness detector (K12 / QNT-14)
    assert check_vacuous(1e-13, 1e-12, 1.0, 0.2)[0]
    assert check_vacuous(1e-3, 1e-12, 1.5e3, 0.2)[0]
    assert check_vacuous(1e-3, 1e-12, 1.0, 60.0)[0]
    assert evaluate_criterion(0.5, 1.0, "le", is_vacuous=True) == "hampa"

    # 6. Worker parity 1 vs 4 on small mode
    proj_dir = Path(__file__).resolve().parents[1]
    c1 = small_config()
    c1.workers = 1
    c1.write_outputs = False
    c1.project_dir = proj_dir
    r1 = run_pipeline(c1)

    c4 = small_config()
    c4.workers = 4
    c4.write_outputs = False
    c4.project_dir = proj_dir
    r4 = run_pipeline(c4)
    assert r1["grid_checksum_fnv1a"] == r4["grid_checksum_fnv1a"]
