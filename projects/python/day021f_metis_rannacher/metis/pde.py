"""1D Black-Scholes log-price PDE solver with custom Thomas tridiagonal solver."""

from __future__ import annotations

import math
import numpy as np

from .analytic import digital_call_bs, placebo_smooth, vanilla_call_bs


SCHEMES = ("CN_PURE", "IE_PURE", "RAN_2", "RAN_4")
PAYOFFS = ("DIG_CALL", "VAN_CALL", "PLB_SMOOTH")
INITS = ("midpoint", "cell_avg")


def thomas_factor(a: float, b: float, c: float, n: int) -> tuple[np.ndarray, np.ndarray]:
    """Precompute Thomas algorithm LU factors for constant-coefficient tridiagonal matrix."""
    c_prime = np.empty(n, dtype=np.float64)
    inv_denom = np.empty(n, dtype=np.float64)
    inv_d0 = 1.0 / b
    inv_denom[0] = inv_d0
    c_prime[0] = c * inv_d0
    for i in range(1, n):
        inv_d = 1.0 / (b - a * c_prime[i - 1])
        inv_denom[i] = inv_d
        c_prime[i] = c * inv_d
    return c_prime, inv_denom


def thomas_solve_factored(
    a: float, c_prime: np.ndarray, inv_denom: np.ndarray, rhs: np.ndarray
) -> np.ndarray:
    """Solve tridiagonal system using precomputed Thomas factors."""
    n = rhs.shape[0]
    x = np.empty(n, dtype=np.float64)
    x[0] = rhs[0] * inv_denom[0]
    for i in range(1, n):
        x[i] = (rhs[i] - a * x[i - 1]) * inv_denom[i]
    for i in range(n - 2, -1, -1):
        x[i] -= c_prime[i] * x[i + 1]
    return x


def thomas_solve(a: np.ndarray, b: np.ndarray, c: np.ndarray, rhs: np.ndarray) -> np.ndarray:
    """General Thomas tridiagonal solver (for self-test verification)."""
    n = rhs.shape[0]
    c_p = np.empty(n, dtype=np.float64)
    d_p = np.empty(n, dtype=np.float64)
    c_p[0] = c[0] / b[0]
    d_p[0] = rhs[0] / b[0]
    for i in range(1, n):
        denom = b[i] - a[i] * c_p[i - 1]
        c_p[i] = (c[i] / denom) if i < n - 1 else 0.0
        d_p[i] = (rhs[i] - a[i] * d_p[i - 1]) / denom
    x = np.empty(n, dtype=np.float64)
    x[n - 1] = d_p[n - 1]
    for i in range(n - 2, -1, -1):
        x[i] = d_p[i] - c_p[i] * x[i + 1]
    return x


def _initial_payoff(
    x: np.ndarray, dx: float, K: float, r: float, sigma: float, payoff: str, init_mode: str, tau0: float
) -> np.ndarray:
    if payoff == "PLB_SMOOTH":
        S = K * np.exp(x)
        if init_mode == "midpoint":
            v, _, _ = digital_call_bs(S, K, r, sigma, tau0)
            return v
        # 3-point Gauss-Legendre cell average for smooth payoff
        pts = np.array([-math.sqrt(3.0 / 5.0), 0.0, math.sqrt(3.0 / 5.0)]) * (0.5 * dx)
        wts = np.array([5.0 / 18.0, 8.0 / 18.0, 5.0 / 18.0]) * 2.0 * 0.5
        acc = np.zeros_like(x)
        for p, w in zip(pts, wts):
            vp, _, _ = digital_call_bs(K * np.exp(x + p), K, r, sigma, tau0)
            acc += w * vp
        return acc

    if payoff == "DIG_CALL":
        if init_mode == "midpoint":
            v = np.where(x > 0.0, 1.0, 0.0)
            v = np.where(np.abs(x) < 1e-14, 0.5, v)
            return v
        # Exact cell average of 1_{x > 0} on [x_i - dx/2, x_i + dx/2]
        return np.clip((x + 0.5 * dx) / dx, 0.0, 1.0)

    if payoff == "VAN_CALL":
        if init_mode == "midpoint":
            return np.maximum(K * np.exp(x) - K, 0.0)
        # Exact cell average of K*(exp(x) - 1)^+ on [x_i - dx/2, x_i + dx/2]
        lo = np.maximum(0.0, x - 0.5 * dx)
        hi = np.maximum(0.0, x + 0.5 * dx)
        return (K / dx) * ((np.exp(hi) - hi) - (np.exp(lo) - lo))

    raise ValueError(f"Unknown payoff: {payoff}")


def _boundary_values(
    S_left: float, S_right: float, K: float, r: float, sigma: float, tau: float, payoff: str, tau0: float
) -> tuple[float, float]:
    if tau <= 0.0:
        if payoff == "DIG_CALL":
            return 0.0, 1.0
        if payoff == "VAN_CALL":
            return 0.0, max(S_right - K, 0.0)
        v_l, _, _ = digital_call_bs(S_left, K, r, sigma, tau0)
        v_r, _, _ = digital_call_bs(S_right, K, r, sigma, tau0)
        return float(v_l), float(v_r)

    if payoff == "DIG_CALL":
        v_l, _, _ = digital_call_bs(S_left, K, r, sigma, tau)
        v_r, _, _ = digital_call_bs(S_right, K, r, sigma, tau)
        return float(v_l), float(v_r)
    if payoff == "VAN_CALL":
        v_l, _, _ = vanilla_call_bs(S_left, K, r, sigma, tau)
        v_r, _, _ = vanilla_call_bs(S_right, K, r, sigma, tau)
        return float(v_l), float(v_r)
    v_l, _, _ = placebo_smooth(S_left, K, r, sigma, tau, tau0=tau0)
    v_r, _, _ = placebo_smooth(S_right, K, r, sigma, tau, tau0=tau0)
    return float(v_l), float(v_r)


def solve_pde(
    K: float,
    r: float,
    sigma: float,
    T: float,
    nx: int,
    nt: int,
    scheme: str,
    payoff: str,
    init_mode: str = "midpoint",
    subcell_shift: float = 0.0,
    tau0: float = 0.25,
) -> dict[str, np.ndarray | float]:
    """Solve 1D Black-Scholes PDE in log-price x = ln(S/K) and return grid, V, Delta, Gamma."""
    if scheme not in SCHEMES:
        raise ValueError(f"Unknown scheme: {scheme}")
    if payoff not in PAYOFFS:
        raise ValueError(f"Unknown payoff: {payoff}")

    x_max = max(5.0 * sigma * math.sqrt(T), 3.5)
    x = np.linspace(-x_max, x_max, nx + 1, dtype=np.float64) + subcell_shift
    dx = float(x[1] - x[0])
    dt = T / float(nt)
    S = K * np.exp(x)

    # Spatial operator L: a*V_{i-1} + b*V_i + c*V_{i+1}
    drift = r - 0.5 * sigma * sigma
    diff = 0.5 * sigma * sigma
    a_op = diff / (dx * dx) - drift / (2.0 * dx)
    b_op = -2.0 * diff / (dx * dx) - r
    c_op = diff / (dx * dx) + drift / (2.0 * dx)

    V = _initial_payoff(x, dx, K, r, sigma, payoff, init_mode, tau0)
    n_int = nx - 1

    def step_theta(V_cur: np.ndarray, tau_cur: float, step_dt: float, theta: float, factors=None):
        tau_next = tau_cur + step_dt
        bc_l0, bc_r0 = _boundary_values(float(S[0]), float(S[-1]), K, r, sigma, tau_cur, payoff, tau0)
        bc_l1, bc_r1 = _boundary_values(float(S[0]), float(S[-1]), K, r, sigma, tau_next, payoff, tau0)

        a_lhs = -theta * step_dt * a_op
        b_lhs = 1.0 - theta * step_dt * b_op
        c_lhs = -theta * step_dt * c_op

        if factors is None:
            c_prime, inv_denom = thomas_factor(a_lhs, b_lhs, c_lhs, n_int)
        else:
            c_prime, inv_denom = factors

        V_int = V_cur[1:-1]
        if theta < 1.0:
            one_m = (1.0 - theta) * step_dt
            rhs = (
                V_int
                + one_m * (a_op * V_cur[:-2] + b_op * V_int + c_op * V_cur[2:])
            )
        else:
            rhs = V_int.copy()

        rhs[0] -= a_lhs * bc_l1
        rhs[-1] -= c_lhs * bc_r1

        V_next = np.empty_like(V_cur)
        V_next[0] = bc_l1
        V_next[-1] = bc_r1
        V_next[1:-1] = thomas_solve_factored(a_lhs, c_prime, inv_denom, rhs)
        return V_next, tau_next

    tau_now = 0.0
    if scheme == "CN_PURE":
        fac = thomas_factor(-0.5 * dt * a_op, 1.0 - 0.5 * dt * b_op, -0.5 * dt * c_op, n_int)
        for _ in range(nt):
            V, tau_now = step_theta(V, tau_now, dt, 0.5, fac)
    elif scheme == "IE_PURE":
        fac = thomas_factor(-dt * a_op, 1.0 - dt * b_op, -dt * c_op, n_int)
        for _ in range(nt):
            V, tau_now = step_theta(V, tau_now, dt, 1.0, fac)
    elif scheme == "RAN_2":
        half_dt = 0.5 * dt
        fac_ie = thomas_factor(-half_dt * a_op, 1.0 - half_dt * b_op, -half_dt * c_op, n_int)
        fac_cn = thomas_factor(-0.5 * dt * a_op, 1.0 - 0.5 * dt * b_op, -0.5 * dt * c_op, n_int)
        for _ in range(2):
            V, tau_now = step_theta(V, tau_now, half_dt, 1.0, fac_ie)
        for _ in range(nt - 1):
            V, tau_now = step_theta(V, tau_now, dt, 0.5, fac_cn)
    elif scheme == "RAN_4":
        half_dt = 0.5 * dt
        fac_ie = thomas_factor(-half_dt * a_op, 1.0 - half_dt * b_op, -half_dt * c_op, n_int)
        fac_cn = thomas_factor(-0.5 * dt * a_op, 1.0 - 0.5 * dt * b_op, -0.5 * dt * c_op, n_int)
        for _ in range(4):
            V, tau_now = step_theta(V, tau_now, half_dt, 1.0, fac_ie)
        for _ in range(nt - 2):
            V, tau_now = step_theta(V, tau_now, dt, 0.5, fac_cn)

    # Central 2nd-order differences in x, chain rule to S
    V_x = np.empty_like(V)
    V_xx = np.empty_like(V)
    V_x[1:-1] = (V[2:] - V[:-2]) / (2.0 * dx)
    V_xx[1:-1] = (V[2:] - 2.0 * V[1:-1] + V[:-2]) / (dx * dx)
    V_x[0] = (V[1] - V[0]) / dx
    V_x[-1] = (V[-1] - V[-2]) / dx
    V_xx[0] = V_xx[1]
    V_xx[-1] = V_xx[-2]

    delta = V_x / S
    gamma = (V_xx - V_x) / (S * S)

    lam = (sigma * sigma * dt) / (2.0 * dx * dx)
    g_cn = (1.0 - 2.0 * lam) / (1.0 + 2.0 * lam)

    return {
        "x": x,
        "S": S,
        "dx": dx,
        "dt": dt,
        "lambda": lam,
        "g_cn": g_cn,
        "V": V,
        "delta": delta,
        "gamma": gamma,
    }
