"""Implied volatility solver (bisection + Newton-Raphson) on own Black-Scholes formula."""

from __future__ import annotations

import math
from lsv.bs import bs_call, bs_vega


def implied_vol_call(
    price: float, s0: float, k: float, t: float, r: float, q: float, tol: float = 1e-10
) -> float:
    """Invert Black-Scholes call price for implied volatility."""
    intrinsic = max(s0 * math.exp(-q * t) - k * math.exp(-r * t), 0.0)
    upper = s0 * math.exp(-q * t)
    if price <= intrinsic + 1e-12:
        return 1e-6
    if price >= upper - 1e-12:
        return 5.0

    lo, hi = 1e-5, 3.0
    for _ in range(60):
        mid = 0.5 * (lo + hi)
        if bs_call(s0, k, t, r, q, mid) < price:
            lo = mid
        else:
            hi = mid
        if hi - lo < 1e-5:
            break

    sig = 0.5 * (lo + hi)
    for _ in range(20):
        diff = bs_call(s0, k, t, r, q, sig) - price
        if abs(diff) < tol:
            return sig
        vega = bs_vega(s0, k, t, r, q, sig)
        if vega < 1e-12:
            break
        sig_new = sig - diff / vega
        if sig_new <= 1e-6 or sig_new >= 5.0:
            break
        sig = sig_new
    return sig
