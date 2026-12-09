"""Oscillation metrics for Delta, Gamma, and log-log convergence slope."""

from __future__ import annotations

import math
import numpy as np

from .analytic import digital_call_bs, placebo_smooth, vanilla_call_bs


def _exact_for_payoff(
    S: np.ndarray, K: float, r: float, sigma: float, T: float, payoff: str, tau0: float = 0.25
) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    if payoff == "DIG_CALL":
        return digital_call_bs(S, K, r, sigma, T)
    if payoff == "VAN_CALL":
        return vanilla_call_bs(S, K, r, sigma, T)
    if payoff == "PLB_SMOOTH":
        return placebo_smooth(S, K, r, sigma, T, tau0=tau0)
    raise ValueError(f"Unknown payoff: {payoff}")


def compute_oscillation_metrics(
    pde_out: dict[str, np.ndarray | float],
    K: float,
    r: float,
    sigma: float,
    T: float,
    payoff: str,
    tau0: float = 0.25,
) -> dict[str, float]:
    """Compute price/Greek errors and Gamma oscillation metrics in [-2*sigma*sqrt(T), +2*sigma*sqrt(T)]."""
    x = pde_out["x"]
    S = pde_out["S"]
    V_num = pde_out["V"]
    d_num = pde_out["delta"]
    g_num = pde_out["gamma"]

    V_ex, d_ex, g_ex = _exact_for_payoff(S, K, r, sigma, T, payoff, tau0=tau0)

    band = 2.0 * sigma * math.sqrt(T)
    mask = (x >= -band) & (x <= band)

    tv_num = float(np.sum(np.abs(np.diff(g_num[mask]))))
    tv_ex = float(np.sum(np.abs(np.diff(g_ex[mask]))))
    tv_excess_gamma = max(0.0, tv_num - tv_ex)

    max_price_err = float(np.max(np.abs(V_num[mask] - V_ex[mask])))
    max_delta_err = float(np.max(np.abs(d_num[mask] - d_ex[mask])))
    max_gamma_err = float(np.max(np.abs(g_num[mask] - g_ex[mask])))

    def _sign_flips(arr: np.ndarray) -> int:
        d = np.diff(arr)
        s = np.sign(d)
        nz = s[np.abs(d) > 1e-12]
        if nz.size < 2:
            return 0
        return int(np.sum(nz[1:] * nz[:-1] < 0))

    flips_excess = max(0, _sign_flips(g_num[mask]) - _sign_flips(g_ex[mask]))

    # Normalized Gamma oscillation relative to peak exact |Gamma|
    g_scale = max(float(np.max(np.abs(g_ex[mask]))), 1e-12)
    norm_tv_excess_gamma = tv_excess_gamma / g_scale

    return {
        "max_price_err": max_price_err,
        "max_delta_err": max_delta_err,
        "max_gamma_err": max_gamma_err,
        "tv_excess_gamma": tv_excess_gamma,
        "norm_tv_excess_gamma": norm_tv_excess_gamma,
        "sign_flips_excess": float(flips_excess),
    }


def ols_log_slope(xs: list[float] | np.ndarray, ys: list[float] | np.ndarray) -> float:
    """OLS slope of log(y) vs log(x)."""
    x_arr = np.asarray(xs, dtype=np.float64)
    y_arr = np.asarray(ys, dtype=np.float64)
    mask = (x_arr > 0.0) & (y_arr > 0.0)
    if int(np.sum(mask)) < 2:
        return 0.0
    lx = np.log(x_arr[mask])
    ly = np.log(y_arr[mask])
    mx = float(np.mean(lx))
    my = float(np.mean(ly))
    den = float(np.sum((lx - mx) ** 2))
    if den <= 0.0:
        return 0.0
    return float(np.sum((lx - mx) * (ly - my)) / den)
