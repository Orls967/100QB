"""1D Black-Scholes closed-form & Bermudan PDE reference (Crank-Nicolson + Rannacher)."""

from __future__ import annotations

import math
import numpy as np
from scipy.linalg import solve_banded


def norm_cdf(x: float) -> float:
    return 0.5 * math.erfc(-x / math.sqrt(2.0))


def bs_price(S0: float, K: float, r: float, sigma: float, T: float, is_call: bool) -> float:
    if T <= 0.0:
        return max(S0 - K, 0.0) if is_call else max(K - S0, 0.0)
    vol = sigma * math.sqrt(T)
    d1 = (math.log(S0 / K) + (r + 0.5 * sigma * sigma) * T) / vol
    d2 = d1 - vol
    disc = math.exp(-r * T)
    if is_call:
        return S0 * norm_cdf(d1) - K * disc * norm_cdf(d2)
    return K * disc * norm_cdf(-d2) - S0 * norm_cdf(-d1)


def _solve_tridiag(a_sub: np.ndarray, b_diag: np.ndarray, c_sup: np.ndarray, rhs: np.ndarray) -> np.ndarray:
    """Solve tridiagonal system via scipy.linalg.solve_banded on interior nodes."""
    ab = np.zeros((3, len(b_diag)), dtype=np.float64)
    ab[0, 1:] = c_sup
    ab[1, :] = b_diag
    ab[2, :-1] = a_sub
    return solve_banded((1, 1), ab, rhs, overwrite_ab=True, overwrite_b=False)


def bermudan_pde(
    S0: float,
    K: float,
    r: float,
    sigma: float,
    T: float,
    M: int,
    is_call: bool = False,
    nx: int = 801,
    n_sub: int = 32,
) -> float:
    """Price Bermudan Put/Call via 1D log-price CN + 4-step Rannacher PDE."""
    x_max = max(5.0 * sigma * math.sqrt(T), 3.0)
    x = np.linspace(-x_max, x_max, nx, dtype=np.float64)
    dx = x[1] - x[0]
    S_grid = K * np.exp(x)
    payoff = np.maximum(S_grid - K, 0.0) if is_call else np.maximum(K - S_grid, 0.0)

    V = payoff.copy()
    dt_interval = T / M
    dt = dt_interval / n_sub
    mu = r - 0.5 * sigma * sigma
    diff = 0.5 * sigma * sigma

    alpha = diff / (dx * dx)
    beta = mu / (2.0 * dx)
    # Spatial operator L: L_low * V_{i-1} + L_mid * V_i + L_up * V_{i+1}
    L_low = alpha - beta
    L_mid = -2.0 * alpha - r
    L_up = alpha + beta

    n_int = nx - 2

    def step_theta(V_in: np.ndarray, dt_step: float, theta: float, tau_next: float) -> np.ndarray:
        a_sub = np.full(n_int - 1, -theta * dt_step * L_low, dtype=np.float64)
        b_diag = np.full(n_int, 1.0 - theta * dt_step * L_mid, dtype=np.float64)
        c_sup = np.full(n_int - 1, -theta * dt_step * L_up, dtype=np.float64)

        V_int = V_in[1:-1]
        rhs = V_int + (1.0 - theta) * dt_step * (
            L_low * V_in[:-2] + L_mid * V_int + L_up * V_in[2:]
        )

        if is_call:
            bc_lo = 0.0
            bc_hi = S_grid[-1] - K * math.exp(-r * tau_next)
        else:
            bc_lo = K * math.exp(-r * tau_next) - S_grid[0]
            bc_hi = 0.0

        rhs[0] += theta * dt_step * L_low * bc_lo
        rhs[-1] += theta * dt_step * L_up * bc_hi

        V_out = V_in.copy()
        V_out[0] = bc_lo
        V_out[-1] = bc_hi
        V_out[1:-1] = _solve_tridiag(a_sub, b_diag, c_sup, rhs)
        return V_out

    tau = 0.0
    for interval in range(M):
        # 4 half-steps of Implicit Euler (Rannacher startup after each exercise date)
        for _ in range(4):
            tau += 0.5 * dt
            V = step_theta(V, 0.5 * dt, 1.0, tau)
        # Remaining n_sub - 2 steps of Crank-Nicolson
        for _ in range(n_sub - 2):
            tau += dt
            V = step_theta(V, dt, 0.5, tau)
        # Bermudan exercise projection at intermediate exercise dates (not at t=0)
        if interval < M - 1:
            V = np.maximum(V, payoff)

    x0 = math.log(S0 / K)
    return float(np.interp(x0, x, V))
