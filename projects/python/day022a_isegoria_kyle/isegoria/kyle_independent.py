"""Engine 3 (independent): Direct equilibrium solver from definition without backward recursion."""

from __future__ import annotations

import math
from dataclasses import dataclass
import numpy as np
from scipy.optimize import root


@dataclass(frozen=True)
class KyleIndependentResult:
    n_auctions: int
    sigma0: float
    sigma_u: float
    lambdas: np.ndarray
    betas: np.ndarray
    sigmas: np.ndarray
    expected_profit: float
    max_residual: float


def solve_kyle_independent(
    n_auctions: int,
    sigma0: float,
    sigma_u: float,
    init_scale: float = 1.0,
) -> KyleIndependentResult:
    """Solve Kyle (1985) equilibrium directly via 2N x 2N root-finding on FOC + MM efficiency."""
    if n_auctions < 1 or sigma0 <= 0.0 or sigma_u <= 0.0:
        raise ValueError("Invalid parameters for solve_kyle_independent")

    dt = 1.0 / float(n_auctions)
    su2 = sigma_u * sigma_u
    n = n_auctions

    def equilibrium_residual(x: np.ndarray) -> np.ndarray:
        beta = np.exp(x[:n])
        lam = np.exp(x[n:])

        # Forward residual variance evolution under arbitrary (beta, lam)
        sig = np.empty(n + 1, dtype=np.float64)
        sig[0] = sigma0
        for k in range(n):
            a_k = 1.0 - lam[k] * beta[k] * dt
            sig[k + 1] = (a_k * a_k) * sig[k] + (lam[k] * lam[k]) * su2 * dt

        # Semi-strong market-maker efficiency: lam_k = Cov(e_{k-1}, y_k) / Var(y_k)
        res_mm = np.empty(n, dtype=np.float64)
        for k in range(n):
            res_mm[k] = lam[k] - (beta[k] * sig[k]) / ((beta[k] * beta[k]) * dt * sig[k] + su2)

        # Insider first-order optimality: dPi/d(beta_k) = 0 (analytic chain rule on Pi(beta; lam))
        g = np.zeros(n + 1, dtype=np.float64)
        for k in range(n - 1, -1, -1):
            a_k = 1.0 - lam[k] * beta[k] * dt
            g[k] = beta[k] * dt * a_k + (a_k * a_k) * g[k + 1]

        res_ins = np.empty(n, dtype=np.float64)
        for k in range(n):
            a_k = 1.0 - lam[k] * beta[k] * dt
            res_ins[k] = dt * (1.0 - 2.0 * lam[k] * beta[k] * dt) * sig[k] - 2.0 * lam[k] * dt * a_k * sig[k] * g[k + 1]

        return np.concatenate([res_mm, res_ins])

    lam0 = np.full(n, 0.7 * init_scale * math.sqrt(sigma0) / sigma_u, dtype=np.float64)
    bet0 = np.full(n, 1.4 * init_scale * sigma_u / math.sqrt(sigma0), dtype=np.float64)
    x0 = np.log(np.concatenate([bet0, lam0]))

    sol = root(equilibrium_residual, x0, method="hybr", tol=1e-12)
    max_res = float(np.max(np.abs(sol.fun)))
    if not sol.success and max_res > 1e-9:
        sol_lm = root(equilibrium_residual, x0, method="lm", tol=1e-12)
        if float(np.max(np.abs(sol_lm.fun))) < max_res:
            sol = sol_lm
            max_res = float(np.max(np.abs(sol.fun)))

    if max_res > 1e-8:
        raise RuntimeError(f"Independent solver failed at N={n}: max_res={max_res:.3e} ({sol.message})")

    beta = np.exp(sol.x[:n])
    lam = np.exp(sol.x[n:])
    sig = np.empty(n + 1, dtype=np.float64)
    sig[0] = sigma0
    expected_profit = 0.0
    for k in range(n):
        expected_profit += float(beta[k] * dt * (1.0 - lam[k] * beta[k] * dt) * sig[k])
        a_k = 1.0 - lam[k] * beta[k] * dt
        sig[k + 1] = (a_k * a_k) * sig[k] + (lam[k] * lam[k]) * su2 * dt

    return KyleIndependentResult(
        n_auctions=n,
        sigma0=sigma0,
        sigma_u=sigma_u,
        lambdas=lam,
        betas=beta,
        sigmas=sig,
        expected_profit=expected_profit,
        max_residual=max_res,
    )
