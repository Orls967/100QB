"""Single pytest selftest for Lagom (day022e, Q23)."""

from __future__ import annotations

import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

os.environ["OMP_NUM_THREADS"] = "1"
os.environ["OPENBLAS_NUM_THREADS"] = "1"
os.environ["MKL_NUM_THREADS"] = "1"

import numpy as np
from scipy.stats import norm

from lagom.eval import run_vacuous_detector_probes
from lagom.grid import DEFAULT_SEED, build_full_grid, compute_grid_checksum, find_cell_by_key, run_grid
from lagom.identity import verify_master_identity_convergence
from lagom.market import PORTFOLIO_NAMES, simulate_cell_paths
from lagom.rng import derive_seed, make_rng
from lagom.stationary import stationary_cross_sec_var
from lagom.weights import (
    build_cov_matrix,
    closed_form_ew_gamma_star,
    excess_growth_rate,
    initial_zipf_weights,
    normalize_log_weights,
    portfolio_weights,
    volatility_vector,
)


def test_lagom_selftest() -> None:
    """Verify PRNG, z_crit, weights, gamma*, master identity, placebo, permutation, stationary var, parity, CRN, ID lookup, and vacuous probes."""
    # 1. PRNG fixed vector & z_crit
    r1 = make_rng(derive_seed(DEFAULT_SEED, 0, 1))
    r2 = make_rng(derive_seed(DEFAULT_SEED, 0, 1))
    assert np.array_equal(r1.standard_normal(16), r2.standard_normal(16))
    z_crit = float(norm.ppf(1.0 - 0.05 / 20.0))
    assert abs(z_crit - 2.8070) < 1e-3

    # 2. Weights sum=1 & limits
    mu = normalize_log_weights(np.log(initial_zipf_weights(15))[None, :])
    assert abs(float(np.sum(mu)) - 1.0) < 1e-13
    ew = portfolio_weights(mu, "EW")
    dw0 = portfolio_weights(mu, "DW", 1e-9)
    dw1 = portfolio_weights(mu, "DW", 1.0 - 1e-9)
    assert np.max(np.abs(dw0 - ew)) < 1e-7
    assert np.max(np.abs(dw1 - mu)) < 1e-7

    # 3. Closed-form gamma*_EW vs numerical a_mat
    sig = volatility_vector(15, True, DEFAULT_SEED)
    a_mat = build_cov_matrix(sig, 0.3)
    assert abs(float(excess_growth_rate(ew, a_mat)[0]) - closed_form_ew_gamma_star(sig, 0.3)) < 1e-12

    # 4. Master identity at fine dt & convergence order >= 0.5
    id_res = verify_master_identity_convergence(DEFAULT_SEED)
    assert id_res["err_fine"] < 5e-3
    assert id_res["emp_order"] >= 0.5

    # 5. Market placebo == 0 & permutation invariance
    s1 = simulate_cell_paths(10, 0.3, 0.15, True, 5, 16, derive_seed(DEFAULT_SEED, 55, 1), DEFAULT_SEED)
    assert np.max(np.abs(s1["M"]["rel_growth"])) == 0.0
    perm = make_rng(99).permutation(10)
    s2 = simulate_cell_paths(10, 0.3, 0.15, True, 5, 16, derive_seed(DEFAULT_SEED, 55, 1), DEFAULT_SEED, perm=perm)
    assert np.max(np.abs(s1["EW"]["rel_growth"] - s2["EW"]["rel_growth"])) < 1e-12

    # 6. Stationary variance small case
    s_stat = simulate_cell_paths(20, 0.0, 0.30, False, 15, 64, derive_seed(DEFAULT_SEED, 66, 1), DEFAULT_SEED)
    theo_v = stationary_cross_sec_var(20, 0.25, 0.30)
    emp_v = float(np.mean(s_stat["_diag"]["cross_var_x_final"]))
    assert abs(emp_v - theo_v) < 0.05

    # 7. Worker 1 vs 4 parity & CRN bit-identical
    g1 = run_grid(small_mode=True, workers=1, seed=DEFAULT_SEED)
    g4 = run_grid(small_mode=True, workers=4, seed=DEFAULT_SEED)
    assert compute_grid_checksum(g1) == compute_grid_checksum(g4)
    s_a = simulate_cell_paths(10, 0.0, 0.15, False, 5, 16, derive_seed(DEFAULT_SEED, 0, 1), DEFAULT_SEED)
    s_b = simulate_cell_paths(10, 0.0, 0.15, False, 5, 16, derive_seed(DEFAULT_SEED, 0, 1), DEFAULT_SEED)
    for k in PORTFOLIO_NAMES:
        assert np.array_equal(s_a[k]["rel_growth"], s_b[k]["rel_growth"])

    # 8. Explicit ID lookup finds all hypothesis cells in full grid specs
    full_dummy = [{"spec": sp} for sp in build_full_grid()]
    assert len(full_dummy) == 480
    for n, r, k, h, t in [(50, 0.0, 0.15, False, 10), (50, 0.0, -0.03, False, 10), (100, 0.0, 0.15, False, 10), (50, 0.6, 0.15, False, 10)]:
        assert find_cell_by_key(full_dummy, n, r, k, h, t) is not None

    # 9. Vacuous detector 3 probes
    assert run_vacuous_detector_probes() == 3
