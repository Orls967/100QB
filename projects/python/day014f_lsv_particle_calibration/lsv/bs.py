"""Black-Scholes European option pricing and Greeks."""

from __future__ import annotations

import math
import numpy as np
from scipy.special import ndtr


def norm_cdf(x: float | np.ndarray) -> float | np.ndarray:
    return ndtr(x)


def norm_pdf(x: float) -> float:
    return math.exp(-0.5 * x * x) / math.sqrt(2.0 * math.pi)


def bs_call(s: float, k: float, t: float, r: float, q: float, sigma: float) -> float:
    if t <= 0.0:
        return max(s - k, 0.0)
    if sigma <= 0.0:
        return max(s * math.exp(-q * t) - k * math.exp(-r * t), 0.0)
    vol_sqrt_t = sigma * math.sqrt(t)
    d1 = (math.log(s / k) + (r - q + 0.5 * sigma * sigma) * t) / vol_sqrt_t
    d2 = d1 - vol_sqrt_t
    return float(s * math.exp(-q * t) * ndtr(d1) - k * math.exp(-r * t) * ndtr(d2))


def bs_put(s: float, k: float, t: float, r: float, q: float, sigma: float) -> float:
    if t <= 0.0:
        return max(k - s, 0.0)
    if sigma <= 0.0:
        return max(k * math.exp(-r * t) - s * math.exp(-q * t), 0.0)
    vol_sqrt_t = sigma * math.sqrt(t)
    d1 = (math.log(s / k) + (r - q + 0.5 * sigma * sigma) * t) / vol_sqrt_t
    d2 = d1 - vol_sqrt_t
    return float(k * math.exp(-r * t) * ndtr(-d2) - s * math.exp(-q * t) * ndtr(-d1))


def bs_vega(s: float, k: float, t: float, r: float, q: float, sigma: float) -> float:
    if t <= 0.0 or sigma <= 0.0:
        return 0.0
    vol_sqrt_t = sigma * math.sqrt(t)
    d1 = (math.log(s / k) + (r - q + 0.5 * sigma * sigma) * t) / vol_sqrt_t
    return s * math.exp(-q * t) * norm_pdf(d1) * math.sqrt(t)
