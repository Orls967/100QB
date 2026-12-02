"""Independent Crank-Nicolson + Rannacher PDE solver for local volatility target surface."""

from __future__ import annotations

import math
import numpy as np
from scipy.linalg import solve_banded


def target_local_vol(s: np.ndarray | float, t: float, s0: float = 100.0) -> np.ndarray | float:
    """Known synthetic local volatility surface sigma_loc(S, t)."""
    sigma0 = 0.20
    alpha_skew = 0.30
    log_m = np.log(s0 / np.maximum(s, 1e-8))
    return sigma0 * (1.0 + alpha_skew * np.tanh(log_m / 0.35)) * (1.0 + 0.15 * math.exp(-t))


def pde_local_vol_call(
    s0: float,
    k_strike: float,
    t_horizon: float,
    r: float,
    q: float,
    nx: int = 401,
    nt: int = 400,
    x_min: float = -2.5,
    x_max: float = 2.5,
    const_sigma: float | None = None,
) -> float:
    """Solve 1D Black-Scholes/Dupire backward PDE on log-spot x = ln(S/S0) via Crank-Nicolson + 4 Rannacher half-steps."""
    dx = (x_max - x_min) / (nx - 1)
    x = np.linspace(x_min, x_max, nx)
    s_grid = s0 * np.exp(x)
    dt = t_horizon / nt

    # Initial condition at tau = 0 (maturity T)
    v = np.maximum(s_grid - k_strike, 0.0)
    idx_s0 = (nx - 1) // 2  # x[idx_s0] == 0.0 -> S == S0

    def step_implicit_or_cn(v_cur: np.ndarray, tau_mid: float, d_tau: float, theta_imp: float) -> np.ndarray:
        t_cal = max(t_horizon - tau_mid, 0.0)
        if const_sigma is not None:
            sig2 = np.full(nx, const_sigma * const_sigma)
        else:
            sig = target_local_vol(s_grid, t_cal, s0=s0)
            sig2 = sig * sig

        a_coef = 0.5 * sig2 / (dx * dx) - (r - q - 0.5 * sig2) / (2.0 * dx)
        b_coef = -sig2 / (dx * dx) - r
        c_coef = 0.5 * sig2 / (dx * dx) + (r - q - 0.5 * sig2) / (2.0 * dx)

        # Interior nodes 1..nx-2; boundary 0 (V=0), nx-1 (V = S_max*e^{-q*tau} - K*e^{-r*tau})
        m = nx - 2
        # LHS matrix (I - theta_imp * d_tau * L)
        ab = np.zeros((3, m))
        ab[0, 1:] = -theta_imp * d_tau * c_coef[1 : nx - 2]  # superdiagonal
        ab[1, :] = 1.0 - theta_imp * d_tau * b_coef[1 : nx - 1]  # diagonal
        ab[2, :-1] = -theta_imp * d_tau * a_coef[2 : nx - 1]  # subdiagonal

        # RHS (I + (1 - theta_imp) * d_tau * L) * v_cur
        w = 1.0 - theta_imp
        rhs = v_cur[1 : nx - 1].copy()
        if w > 0.0:
            l_v = (
                a_coef[1 : nx - 1] * v_cur[0 : nx - 2]
                + b_coef[1 : nx - 1] * v_cur[1 : nx - 1]
                + c_coef[1 : nx - 1] * v_cur[2:nx]
            )
            rhs += w * d_tau * l_v

        tau_next = tau_mid + 0.5 * d_tau
        bc_right_next = s_grid[-1] * math.exp(-q * tau_next) - k_strike * math.exp(-r * tau_next)
        rhs[-1] += theta_imp * d_tau * c_coef[nx - 2] * bc_right_next

        v_next = np.empty_like(v_cur)
        v_next[0] = 0.0
        v_next[-1] = bc_right_next
        v_next[1 : nx - 1] = solve_banded((1, 1), ab, rhs)
        return v_next

    # 4 Rannacher half-steps (fully implicit, theta=1.0) for first 2 full steps
    tau = 0.0
    for _ in range(4):
        v = step_implicit_or_cn(v, tau + 0.25 * dt, 0.5 * dt, 1.0)
        tau += 0.5 * dt
    # Remaining nt - 2 Crank-Nicolson steps
    for _ in range(2, nt):
        v = step_implicit_or_cn(v, tau + 0.5 * dt, dt, 0.5)
        tau += dt

    return float(v[idx_s0])
