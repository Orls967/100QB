"""Exact Black-Scholes analytical prices and Greeks for DIG_CALL, VAN_CALL, and PLB_SMOOTH."""

from __future__ import annotations

import math
import numpy as np
from scipy.special import ndtr


_INV_SQRT2PI = 1.0 / math.sqrt(2.0 * math.pi)


def norm_cdf(x: np.ndarray | float) -> np.ndarray | float:
    return ndtr(x)


def norm_pdf(x: np.ndarray | float) -> np.ndarray | float:
    return _INV_SQRT2PI * np.exp(-0.5 * np.asarray(x, dtype=np.float64) ** 2)


def digital_call_bs(
    S: np.ndarray | float, K: float, r: float, sigma: float, T: float
) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    """Exact Cash-or-Nothing Digital Call price, Delta, and Gamma."""
    S_arr = np.asarray(S, dtype=np.float64)
    sqrtT = math.sqrt(T)
    sig_sqrtT = sigma * sqrtT
    d2 = (np.log(S_arr / K) + (r - 0.5 * sigma * sigma) * T) / sig_sqrtT
    disc = math.exp(-r * T)
    phi = norm_pdf(d2)
    val = disc * norm_cdf(d2)
    delta = (disc * phi) / (S_arr * sig_sqrtT)
    gamma = -(disc * phi) / (S_arr * S_arr * sig_sqrtT) * (1.0 + d2 / sig_sqrtT)
    return val, delta, gamma


def vanilla_call_bs(
    S: np.ndarray | float, K: float, r: float, sigma: float, T: float
) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    """Exact European Vanilla Call price, Delta, and Gamma."""
    S_arr = np.asarray(S, dtype=np.float64)
    sqrtT = math.sqrt(T)
    sig_sqrtT = sigma * sqrtT
    d1 = (np.log(S_arr / K) + (r + 0.5 * sigma * sigma) * T) / sig_sqrtT
    d2 = d1 - sig_sqrtT
    disc = math.exp(-r * T)
    nd1 = norm_cdf(d1)
    nd2 = norm_cdf(d2)
    phi1 = norm_pdf(d1)
    val = S_arr * nd1 - K * disc * nd2
    delta = nd1
    gamma = phi1 / (S_arr * sig_sqrtT)
    return val, delta, gamma


def placebo_smooth(
    S: np.ndarray | float, K: float, r: float, sigma: float, T: float, tau0: float = 0.25
) -> tuple[np.ndarray, np.ndarray, np.ndarray]:
    """C^infinity smooth placebo payoff: Digital Call with initial remaining time tau0."""
    return digital_call_bs(S, K, r, sigma, T + tau0)
