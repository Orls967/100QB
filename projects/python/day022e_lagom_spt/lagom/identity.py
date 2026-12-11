"""Master identity verification and fine-dt convergence order checks."""

from __future__ import annotations

import math

import numpy as np

from lagom.market import DW_PS, simulate_cell_paths
from lagom.rng import derive_seed


def verify_master_identity_convergence(seed: int) -> dict[str, float]:
    """Verify pathwise master identity on N=20, rho=0.3, T=5 across coarse vs fine dt."""
    n_stocks = 20
    rho = 0.3
    kappa = 0.15
    t_years = 5
    n_paths = 512

    # Coarse: n_steps = 52; Fine: 1040; Ultra-fine: 4160 (factor 80x)
    s_coarse = simulate_cell_paths(
        n_stocks, rho, kappa, False, t_years, n_paths, derive_seed(seed, 9001, 1), seed, n_steps_override=52
    )
    s_fine = simulate_cell_paths(
        n_stocks, rho, kappa, False, t_years, n_paths, derive_seed(seed, 9001, 2), seed, n_steps_override=1040
    )
    s_ultra = simulate_cell_paths(
        n_stocks, rho, kappa, False, t_years, n_paths, derive_seed(seed, 9001, 3), seed, n_steps_override=4160
    )

    err_coarse = max(float(np.mean(s_coarse[k]["identity_residual"])) for k in ("EW", "DW25", "DW50", "DW75"))
    err_fine = max(float(np.mean(s_fine[k]["identity_residual"])) for k in ("EW", "DW25", "DW50", "DW75"))
    err_ultra = max(float(np.mean(s_ultra[k]["identity_residual"])) for k in ("EW", "DW25", "DW50", "DW75"))

    # Empirical convergence order between coarse (dt) and ultra (dt/80)
    order = math.log(max(err_coarse, 1e-15) / max(err_ultra, 1e-15)) / math.log(80.0)
    return {
        "err_coarse": err_coarse,
        "err_fine": err_fine,
        "err_ultra": err_ultra,
        "emp_order": order,
        "ew_err_fine": float(np.mean(s_fine["EW"]["identity_residual"])),
        "dw_err_fine": max(float(np.mean(s_fine[k]["identity_residual"])) for k in DW_PS),
    }
