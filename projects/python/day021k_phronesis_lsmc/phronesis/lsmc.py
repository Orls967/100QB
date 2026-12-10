"""Longstaff-Schwartz (LSMC) training, in-sample, and out-of-sample evaluation."""

from __future__ import annotations

import math
import numpy as np


def laguerre_basis(S: np.ndarray, K: float, B: int) -> np.ndarray:
    """Weighted Laguerre polynomial basis of size B on x = S / K."""
    x = S / K
    w = np.exp(-0.5 * x)
    cols = [w]
    if B >= 2:
        cols.append(w * (1.0 - x))
    if B >= 3:
        cols.append(w * (1.0 - 2.0 * x + 0.5 * x * x))
    if B >= 4:
        cols.append(w * (1.0 - 3.0 * x + 1.5 * x * x - (1.0 / 6.0) * x**3))
    if B >= 5:
        cols.append(w * (1.0 - 4.0 * x + 3.0 * x * x - (2.0 / 3.0) * x**3 + (1.0 / 24.0) * x**4))
    if B >= 6:
        cols.append(
            w
            * (
                1.0
                - 5.0 * x
                + 5.0 * x * x
                - (5.0 / 3.0) * x**3
                + (5.0 / 24.0) * x**4
                - (1.0 / 120.0) * x**5
            )
        )
    return np.column_stack(cols[:B])


def simulate_gbm_antithetic(
    S0: float,
    r: float,
    sigma: float,
    T: float,
    M: int,
    n_paths: int,
    rng: np.random.Generator,
) -> np.ndarray:
    """Simulate GBM paths at M uniform dates using antithetic variates."""
    dt = T / M
    drift = (r - 0.5 * sigma * sigma) * dt
    vol = sigma * math.sqrt(dt)
    half = n_paths // 2
    z_half = rng.standard_normal((half, M))
    z = np.vstack([z_half, -z_half])
    if z.shape[0] < n_paths:
        z = np.vstack([z, rng.standard_normal((1, M))])
    log_inc = drift + vol * z
    log_paths = math.log(S0) + np.cumsum(log_inc, axis=1)
    return np.exp(log_paths)


def payoff_fn(S: np.ndarray, K: float, is_call: bool) -> np.ndarray:
    return np.maximum(S - K, 0.0) if is_call else np.maximum(K - S, 0.0)


def train_and_eval_lsmc(
    paths_train: np.ndarray,
    paths_test: np.ndarray,
    K: float,
    r: float,
    T: float,
    B: int,
    is_call: bool,
) -> tuple[float, float, list[np.ndarray | None]]:
    """Train LSMC on paths_train and evaluate both in-sample and OOS lower bounds."""
    n_train, M = paths_train.shape
    dt = T / M
    disc = math.exp(-r * dt)

    # Backward induction on training paths -> compute in-sample cashflows & frozen coeffs
    cf_train = payoff_fn(paths_train[:, -1], K, is_call)
    coeffs: list[np.ndarray | None] = [None] * (M - 1)

    for m in range(M - 2, -1, -1):
        cf_train = cf_train * disc
        S_m = paths_train[:, m]
        imm = payoff_fn(S_m, K, is_call)
        itm = imm > 0.0
        if int(np.sum(itm)) > B + 2:
            X = laguerre_basis(S_m[itm], K, B)
            y = cf_train[itm]
            beta, *_ = np.linalg.lstsq(X, y, rcond=None)
            coeffs[m] = beta
            cont_hat = X @ beta
            ex_mask = np.zeros(n_train, dtype=bool)
            ex_indices = np.flatnonzero(itm)
            ex_mask[ex_indices[imm[itm] >= cont_hat]] = True
            cf_train[ex_mask] = imm[ex_mask]
        else:
            coeffs[m] = None

    lsmc_insample = float(np.mean(cf_train * disc))

    # Forward evaluation on independent paths_test using frozen coeffs
    n_test = paths_test.shape[0]
    alive = np.ones(n_test, dtype=bool)
    pv_test = np.zeros(n_test, dtype=np.float64)

    for m in range(M - 1):
        if not np.any(alive):
            break
        S_m = paths_test[alive, m]
        imm = payoff_fn(S_m, K, is_call)
        itm = imm > 0.0
        beta = coeffs[m]
        if beta is not None and np.any(itm):
            cont_hat = laguerre_basis(S_m[itm], K, B) @ beta
            ex_local = np.zeros_like(itm)
            ex_local[itm] = imm[itm] >= cont_hat
            if np.any(ex_local):
                alive_idx = np.flatnonzero(alive)
                ex_idx = alive_idx[ex_local]
                pv_test[ex_idx] = imm[ex_local] * math.exp(-r * (m + 1) * dt)
                alive[ex_idx] = False

    if np.any(alive):
        pv_test[alive] = payoff_fn(paths_test[alive, -1], K, is_call) * math.exp(-r * T)

    lsmc_oos = float(np.mean(pv_test))
    return lsmc_insample, lsmc_oos, coeffs
