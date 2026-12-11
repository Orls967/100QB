"""Portfolio weight constructors, diversity measures, and excess growth rate."""

from __future__ import annotations

import numpy as np

from lagom.rng import derive_seed, make_rng


def initial_zipf_weights(n: int) -> np.ndarray:
    """Normalized Zipf initial market weights mu_i(0) proportional to 1/i."""
    raw = 1.0 / np.arange(1, n + 1, dtype=np.float64)
    return raw / np.sum(raw)


def volatility_vector(n: int, heterogeneous: bool, design_seed: int) -> np.ndarray:
    """Homogeneous sigma=0.25 or heterogeneous sigma_i = s*exp(0.3*xi_i) with RMS=0.25."""
    if not heterogeneous:
        return np.full(n, 0.25, dtype=np.float64)
    rng = make_rng(derive_seed(design_seed, n, tag=77))
    xi = rng.standard_normal(n)
    raw = np.exp(0.3 * xi)
    rms = float(np.sqrt(np.mean(raw * raw)))
    return raw * (0.25 / rms)


def normalize_log_weights(x: np.ndarray) -> np.ndarray:
    """Numerically stable softmax from log-capitalizations x (shape (..., N))."""
    x_max = np.max(x, axis=-1, keepdims=True)
    e = np.exp(x - x_max)
    return e / np.sum(e, axis=-1, keepdims=True)


def diversity_p(mu: np.ndarray, p: float) -> np.ndarray:
    """Diversity of order p: D_p(mu) = (sum_i mu_i^p)^(1/p)."""
    return np.power(np.sum(np.power(mu, p), axis=-1), 1.0 / p)


def portfolio_weights(mu: np.ndarray, kind: str, p: float = 0.5) -> np.ndarray:
    """Compute portfolio weights: 'M' (market), 'EW' (1/N), or 'DW' (mu^p / sum mu^p)."""
    if kind == "M":
        return mu
    if kind == "EW":
        n = mu.shape[-1]
        return np.broadcast_to(np.full(n, 1.0 / n, dtype=np.float64), mu.shape).copy()
    if kind == "DW":
        mp = np.power(mu, p)
        return mp / np.sum(mp, axis=-1, keepdims=True)
    raise ValueError(f"Unknown portfolio kind: {kind}")


def build_cov_matrix(sigma: np.ndarray, rho: float) -> np.ndarray:
    """Log-capitalization covariance matrix a_ij = sigma_i * sigma_j * (rho + (1-rho)*delta_ij)."""
    outer = np.outer(sigma, sigma)
    a = rho * outer
    np.fill_diagonal(a, sigma * sigma)
    return a


def excess_growth_rate(pi: np.ndarray, a_mat: np.ndarray) -> np.ndarray:
    """Portfolio excess growth rate gamma*_pi = 0.5 * (sum_i pi_i a_ii - pi^T a pi)."""
    diag_a = np.diag(a_mat)
    term1 = np.sum(pi * diag_a, axis=-1)
    pi_a = pi @ a_mat
    term2 = np.sum(pi * pi_a, axis=-1)
    return 0.5 * (term1 - term2)


def closed_form_ew_gamma_star(sigma: np.ndarray, rho: float) -> float:
    """Closed-form excess growth rate for equal-weight portfolio with constant covariance."""
    n = sigma.shape[0]
    a_mat = build_cov_matrix(sigma, rho)
    return 0.5 * (float(np.mean(sigma * sigma)) - float(np.sum(a_mat)) / (n * n))
