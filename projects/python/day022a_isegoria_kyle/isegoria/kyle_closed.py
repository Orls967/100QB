"""Engine 1 (independent): Closed-form single-auction (N=1) Kyle (1985) solution."""

from __future__ import annotations

import math
from dataclasses import dataclass


@dataclass(frozen=True)
class KyleClosedResult:
    beta: float
    lam: float
    expected_profit: float
    sigma1: float
    var_p1: float
    lambda_inf: float


def solve_kyle_closed(sigma0: float, sigma_u: float) -> KyleClosedResult:
    """Closed-form Kyle (1985) equilibrium for N = 1 auction."""
    if sigma0 <= 0.0 or sigma_u <= 0.0:
        raise ValueError("sigma0 and sigma_u must be strictly positive")
    root_s0 = math.sqrt(sigma0)
    beta = sigma_u / root_s0
    lam = root_s0 / (2.0 * sigma_u)
    expected_profit = 0.5 * sigma_u * root_s0
    sigma1 = 0.5 * sigma0
    var_p1 = 0.5 * sigma0
    lambda_inf = root_s0 / sigma_u
    return KyleClosedResult(
        beta=beta,
        lam=lam,
        expected_profit=expected_profit,
        sigma1=sigma1,
        var_p1=var_p1,
        lambda_inf=lambda_inf,
    )
