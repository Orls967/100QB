"""Andersen-Broadie (2004) / Haugh-Kogan (2004) martingale dual upper bound."""

from __future__ import annotations

import math
import numpy as np

from phronesis.lsmc import laguerre_basis, payoff_fn


def _eval_subpaths_continuation(
    S_start: np.ndarray,
    start_m: int,
    M: int,
    K: float,
    r: float,
    sigma: float,
    T: float,
    B: int,
    is_call: bool,
    coeffs: list[np.ndarray | None],
    n_inner: int,
    rng: np.random.Generator,
) -> np.ndarray:
    """Estimate discounted continuation value E_m[V_{m+1}^LSMC] from S_start."""
    n_outer = S_start.shape[0]
    rem_steps = M - 1 - start_m
    dt = T / M
    drift = (r - 0.5 * sigma * sigma) * dt
    vol = sigma * math.sqrt(dt)

    half = n_inner // 2
    z_half = rng.standard_normal((n_outer, half, rem_steps))
    z = np.concatenate([z_half, -z_half], axis=1)
    if z.shape[1] < n_inner:
        z = np.concatenate([z, rng.standard_normal((n_outer, 1, rem_steps))], axis=1)

    log_inc = drift + vol * z
    log_S = np.log(S_start)[:, None, None] + np.cumsum(log_inc, axis=2)
    S_sub = np.exp(log_S)  # (n_outer, n_inner, rem_steps)

    alive = np.ones((n_outer, n_inner), dtype=bool)
    pv = np.zeros((n_outer, n_inner), dtype=np.float64)

    for step_idx in range(rem_steps - 1):
        m = start_m + 1 + step_idx
        if not np.any(alive):
            break
        S_cur = S_sub[:, :, step_idx][alive]
        imm = payoff_fn(S_cur, K, is_call)
        itm = imm > 0.0
        beta = coeffs[m]
        if beta is not None and np.any(itm):
            cont_hat = laguerre_basis(S_cur[itm], K, B) @ beta
            ex_local = np.zeros_like(itm)
            ex_local[itm] = imm[itm] >= cont_hat
            if np.any(ex_local):
                rows, cols = np.nonzero(alive)
                ex_r = rows[ex_local]
                ex_c = cols[ex_local]
                pv[ex_r, ex_c] = imm[ex_local] * math.exp(-r * (m + 1) * dt)
                alive[ex_r, ex_c] = False

    if np.any(alive):
        pv[alive] = payoff_fn(S_sub[:, :, -1][alive], K, is_call) * math.exp(-r * T)

    return np.mean(pv, axis=1)


def andersen_broadie_upper(
    paths_outer: np.ndarray,
    lsmc_oos: float,
    coeffs: list[np.ndarray | None],
    K: float,
    r: float,
    sigma: float,
    T: float,
    B: int,
    is_call: bool,
    n_inner: int,
    rng: np.random.Generator,
) -> float:
    """Compute Andersen-Broadie martingale dual upper bound U."""
    n_outer, M = paths_outer.shape
    dt = T / M

    Z = np.empty((n_outer, M), dtype=np.float64)
    M_mart = np.empty((n_outer, M), dtype=np.float64)

    prev_cont = np.full(n_outer, lsmc_oos, dtype=np.float64)
    mart_cum = np.zeros(n_outer, dtype=np.float64)

    for m in range(M):
        S_m = paths_outer[:, m]
        disc_m = math.exp(-r * (m + 1) * dt)
        imm_m = payoff_fn(S_m, K, is_call)
        z_m = disc_m * imm_m
        Z[:, m] = z_m

        if m < M - 1:
            cont_m = _eval_subpaths_continuation(
                S_m, m, M, K, r, sigma, T, B, is_call, coeffs, n_inner, rng
            )
            beta = coeffs[m]
            if beta is not None:
                itm = imm_m > 0.0
                stop_m = np.zeros(n_outer, dtype=bool)
                if np.any(itm):
                    cont_hat = laguerre_basis(S_m[itm], K, B) @ beta
                    stop_m[itm] = imm_m[itm] >= cont_hat
                V_m = np.where(stop_m, z_m, cont_m)
            else:
                V_m = cont_m
        else:
            cont_m = np.zeros(n_outer, dtype=np.float64)
            V_m = z_m

        dm = V_m - prev_cont
        mart_cum = mart_cum + dm
        M_mart[:, m] = mart_cum
        prev_cont = cont_m

    max_diff = np.max(Z - M_mart, axis=1)
    return float(np.mean(max_diff))
