"""Stationary cross-sectional variance and Wilson confidence bounds."""

from __future__ import annotations

import math


def stationary_cross_sec_var(n_stocks: int, sigma: float, kappa: float) -> float:
    """Theoretical stationary variance E[(1/N) sum (x_i - x_bar)^2] = sigma^2/(2*kappa)*(N-1)/N."""
    if kappa <= 0.0:
        return float("inf")
    return (sigma * sigma) / (2.0 * kappa) * (float(n_stocks - 1) / float(n_stocks))


def wilson_lower_bound(k_succ: int, n_tot: int, z: float) -> float:
    """Wilson score lower confidence bound for binomial proportion."""
    if n_tot <= 0:
        return 0.0
    p = float(k_succ) / float(n_tot)
    z2 = z * z
    denom = 1.0 + z2 / float(n_tot)
    center = p + z2 / (2.0 * float(n_tot))
    rad = z * math.sqrt((p * (1.0 - p) + z2 / (4.0 * float(n_tot))) / float(n_tot))
    return max(0.0, (center - rad) / denom)
