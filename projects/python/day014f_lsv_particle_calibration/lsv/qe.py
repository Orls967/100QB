"""Andersen (2008) Quadratic-Exponential (QE) variance simulation step."""

from __future__ import annotations

import math
import numpy as np
from scipy.special import ndtri


def qe_step(
    v: np.ndarray,
    dt: float,
    kappa: float,
    theta: float,
    xi: float,
    u_var: np.ndarray,
    psi_c: float = 1.5,
) -> np.ndarray:
    """Advance variance array v over dt using Andersen's QE scheme.
    `u_var` is an array of uniform(0, 1) variates of the same shape as `v`.
    """
    if xi <= 1e-12:
        exp_k = math.exp(-kappa * dt)
        return theta + (v - theta) * exp_k

    exp_k = math.exp(-kappa * dt)
    one_minus_e = 1.0 - exp_k
    m = theta + (v - theta) * exp_k
    s2 = (
        v * (xi * xi * exp_k * one_minus_e / kappa)
        + theta * (xi * xi * one_minus_e * one_minus_e / (2.0 * kappa))
    )
    psi = s2 / np.maximum(m * m, 1e-30)

    v_next = np.empty_like(v)
    quad_mask = psi <= psi_c

    if np.any(quad_mask):
        psi_q = np.maximum(psi[quad_mask], 1e-12)
        inv_psi = 2.0 / psi_q
        b2 = inv_psi - 1.0 + np.sqrt(inv_psi * np.maximum(inv_psi - 1.0, 0.0))
        b = np.sqrt(b2)
        a = m[quad_mask] / (1.0 + b2)
        z = ndtri(np.clip(u_var[quad_mask], 1e-12, 1.0 - 1e-12))
        v_next[quad_mask] = a * (b + z) ** 2

    exp_mask = ~quad_mask
    if np.any(exp_mask):
        psi_e = psi[exp_mask]
        p = (psi_e - 1.0) / (psi_e + 1.0)
        beta = (1.0 - p) / np.maximum(m[exp_mask], 1e-15)
        u_e = u_var[exp_mask]
        v_e = np.zeros_like(u_e)
        pos = u_e > p
        if np.any(pos):
            ratio = np.clip((1.0 - p[pos]) / np.maximum(1.0 - u_e[pos], 1e-15), 1.0, 1e15)
            v_e[pos] = np.log(ratio) / beta[pos]
        v_next[exp_mask] = v_e

    return np.maximum(v_next, 0.0)
