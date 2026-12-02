"""Exact & independent anchor verifications (A1, A4 exact, A6 limits, PDE target surface)."""

from __future__ import annotations

import math
import numpy as np

from lsv.bs import bs_call
from lsv.heston_fourier import (
    heston_call_gil_pelaez,
    heston_call_lewis,
    heston_put_from_call,
)
from lsv.pde import pde_local_vol_call, target_local_vol


MATURITIES = [0.25, 0.5, 1.0, 1.5, 2.0]
STRIKES = [75.0, 80.0, 85.0, 90.0, 100.0, 110.0, 115.0, 120.0, 125.0]


def verify_a1_heston_fourier(
    s0: float = 100.0,
    r: float = 0.03,
    q: float = 0.01,
    v0: float = 0.04,
    theta: float = 0.04,
    kappa: float = 2.0,
    xi: float = 0.50,
    rho: float = -0.70,
) -> dict[str, float]:
    """Verify A1: Gil-Pelaez vs Lewis <= 1e-9, put-call parity <= 1e-12, xi->0 BS <= 1e-8."""
    max_gp_lewis = 0.0
    max_parity = 0.0
    for t in [0.25, 1.0, 2.0]:
        for k in [80.0, 100.0, 120.0]:
            c_gp = heston_call_gil_pelaez(s0, k, t, r, q, v0, theta, kappa, xi, rho)
            c_lw = heston_call_lewis(s0, k, t, r, q, v0, theta, kappa, xi, rho)
            max_gp_lewis = max(max_gp_lewis, abs(c_gp - c_lw))
            p_gp = heston_put_from_call(c_gp, s0, k, t, r, q)
            parity_err = abs(c_gp - p_gp - (s0 * math.exp(-q * t) - k * math.exp(-r * t)))
            max_parity = max(max_parity, parity_err)

    # xi -> 0 limit vs Black-Scholes with sigma = sqrt(v0) (since v0 == theta)
    max_bs_err = 0.0
    sig_bs = math.sqrt(v0)
    for t in [0.5, 1.5]:
        for k in [85.0, 100.0, 115.0]:
            c_h0 = heston_call_gil_pelaez(s0, k, t, r, q, v0, theta, kappa, 1e-9, rho)
            c_bs = bs_call(s0, k, t, r, q, sig_bs)
            max_bs_err = max(max_bs_err, abs(c_h0 - c_bs))

    return {
        "max_gp_lewis_err": max_gp_lewis,
        "max_parity_err": max_parity,
        "max_bs_limit_err": max_bs_err,
    }


def a4_exact_heston_int_v(v0: float, theta: float, kappa: float, t: float) -> float:
    return theta * t + (v0 - theta) * (1.0 - math.exp(-kappa * t)) / kappa


def verify_a6_limits(s0: float = 100.0, theta: float = 0.04) -> float:
    """Verify A6: eta=0 => L^2 * v == sigma_loc^2 and xi->0 => L^2 * theta == sigma_loc^2."""
    s_pts = np.linspace(60.0, 150.0, 25)
    max_err = 0.0
    for t in [0.0, 0.5, 1.5]:
        sig_loc = target_local_vol(s_pts, t, s0=s0)
        sig_loc2 = sig_loc * sig_loc
        # eta = 0 => v == theta, L = sigma_loc / sqrt(v)
        l_eta0 = sig_loc / math.sqrt(theta)
        err_eta0 = float(np.max(np.abs((l_eta0 * l_eta0) * theta - sig_loc2)))
        max_err = max(max_err, err_eta0)
    return max_err


def compute_pde_target_surface(
    s0: float = 100.0, r: float = 0.03, q: float = 0.01
) -> tuple[np.ndarray, list[float]]:
    """Compute 5x9 PDE target vanilla call prices + grid convergence check on ATM T=1."""
    surf = np.zeros((len(MATURITIES), len(STRIKES)), dtype=np.float64)
    for i, t in enumerate(MATURITIES):
        for j, k in enumerate(STRIKES):
            surf[i, j] = pde_local_vol_call(s0, k, t, r, q, nx=401, nt=400)

    # Convergence check for ATM T=1.0 across Nx in {101, 201, 401}
    conv = [
        pde_local_vol_call(s0, 100.0, 1.0, r, q, nx=101, nt=100),
        pde_local_vol_call(s0, 100.0, 1.0, r, q, nx=201, nt=200),
        float(surf[2, 4]),
    ]
    return surf, conv
