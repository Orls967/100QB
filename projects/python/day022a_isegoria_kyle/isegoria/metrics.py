"""Domain metrics, log-log convergence regression (QNT-06), and Bonferroni z_crit."""

from __future__ import annotations

import math
import numpy as np
from scipy.stats import norm


def compute_bonferroni_z_crit(m_tests: int = 10, alpha: float = 0.05) -> float:
    """Compute exact two-sided Bonferroni z_crit via scipy.stats.norm.isf."""
    if m_tests < 1 or not (0.0 < alpha < 1.0):
        raise ValueError("Invalid Bonferroni parameters")
    return float(norm.isf(alpha / (2.0 * m_tests)))


def fit_lambda_convergence_exponent(n_values: np.ndarray, rel_errors: np.ndarray) -> tuple[float, float, float]:
    """Fit |lambda_N - lambda_inf| / lambda_inf ~ c * N^{-p} via log-log OLS on N >= 4.

    Returns (exponent_p, intercept_c, r_squared).
    """
    mask = n_values >= 4
    ns = np.asarray(n_values[mask], dtype=np.float64)
    errs = np.asarray(rel_errors[mask], dtype=np.float64)
    if ns.size < 3 or np.any(errs <= 0.0):
        return 0.0, 0.0, 0.0

    lx = np.log(ns)
    ly = np.log(errs)
    slope, intercept = np.polyfit(lx, ly, 1)
    pred = slope * lx + intercept
    ss_res = float(np.sum((ly - pred) ** 2))
    ss_tot = float(np.sum((ly - float(np.mean(ly))) ** 2))
    r2 = 1.0 - (ss_res / ss_tot) if ss_tot > 0.0 else 0.0
    return float(-slope), float(math.exp(intercept)), float(r2)
