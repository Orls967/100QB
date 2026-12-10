"""Engine 2 (independent): Kyle (1985) backward recursion for N sequential auctions."""

from __future__ import annotations

import math
from dataclasses import dataclass
import numpy as np
from scipy.optimize import brentq


@dataclass(frozen=True)
class KyleRecursionResult:
    n_auctions: int
    sigma0: float
    sigma_u: float
    lambdas: np.ndarray
    betas: np.ndarray
    sigmas: np.ndarray
    alphas: np.ndarray
    expected_profit: float
    soc_min: float


def _backward_from_terminal(
    n_auctions: int,
    sigma_u: float,
    sigma_n: float,
) -> tuple[float, np.ndarray, np.ndarray, np.ndarray, np.ndarray, float] | None:
    dt = 1.0 / float(n_auctions)
    su2 = sigma_u * sigma_u
    sig = sigma_n
    alp = 0.0

    lams = np.zeros(n_auctions, dtype=np.float64)
    bets = np.zeros(n_auctions, dtype=np.float64)
    sigs = np.zeros(n_auctions + 1, dtype=np.float64)
    alps = np.zeros(n_auctions + 1, dtype=np.float64)
    sigs[n_auctions] = sig
    alps[n_auctions] = alp
    soc_min = float("inf")

    for k in range(n_auctions - 1, -1, -1):
        if alp == 0.0:
            lam = math.sqrt(sig / (2.0 * su2 * dt))
        else:
            hi = 1.0 / (2.0 * alp)
            c3 = 2.0 * alp * su2 * dt
            c2 = -2.0 * su2 * dt
            c1 = -2.0 * alp * sig
            c0 = sig

            def poly(l_val: float) -> float:
                return ((c3 * l_val + c2) * l_val + c1) * l_val + c0

            lam = brentq(poly, 1e-15, hi * (1.0 - 1e-14), xtol=1e-14, rtol=1e-14, maxiter=200)

        soc = lam * (1.0 - alp * lam)
        if soc <= 0.0:
            return None
        if soc < soc_min:
            soc_min = soc

        bet = lam * su2 / sig
        denom = 1.0 - bet * lam * dt
        if denom <= 0.0:
            return None

        sig_prev = sig / denom
        alp_prev = 1.0 / (4.0 * soc)
        lams[k] = lam
        bets[k] = bet
        sigs[k] = sig_prev
        alps[k] = alp_prev
        sig = sig_prev
        alp = alp_prev

    return float(sigs[0]), lams, bets, sigs, alps, float(soc_min)


def solve_kyle_recursion(n_auctions: int, sigma0: float, sigma_u: float) -> KyleRecursionResult:
    """Solve N-auction Kyle (1985) equilibrium via backward value-function recursion."""
    if n_auctions < 1 or sigma0 <= 0.0 or sigma_u <= 0.0:
        raise ValueError("Invalid parameters for solve_kyle_recursion")

    def residual(sig_n: float) -> float:
        res = _backward_from_terminal(n_auctions, sigma_u, sig_n)
        if res is None:
            return 1e12
        return res[0] - sigma0

    # For N=1, sigma_N = sigma0 / 2; for larger N, sigma_N < sigma0 / 2.
    sig_n_star = brentq(
        residual,
        sigma0 * 1e-12,
        sigma0 * (1.0 - 1e-12),
        xtol=1e-14,
        rtol=1e-14,
        maxiter=250,
    )
    out = _backward_from_terminal(n_auctions, sigma_u, sig_n_star)
    if out is None:
        raise RuntimeError(f"Backward recursion failed at N={n_auctions}, sigma0={sigma0}, sigma_u={sigma_u}")
    _, lams, bets, sigs, alps, soc_min = out

    dt = 1.0 / float(n_auctions)
    su2 = sigma_u * sigma_u
    # V_0(p_0=0, v) = alpha_0 * v^2 + delta_0 => E[V_0] = alpha_0 * Sigma_0 + sum_{k=0}^{N-1} alpha_{k+1} * lambda_k^2 * sigma_u^2 * dt
    delta0 = 0.0
    for k in range(n_auctions):
        delta0 += alps[k + 1] * (lams[k] ** 2) * su2 * dt
    expected_profit = float(alps[0] * sigma0 + delta0)

    return KyleRecursionResult(
        n_auctions=n_auctions,
        sigma0=sigma0,
        sigma_u=sigma_u,
        lambdas=lams,
        betas=bets,
        sigmas=sigs,
        alphas=alps,
        expected_profit=expected_profit,
        soc_min=soc_min,
    )
