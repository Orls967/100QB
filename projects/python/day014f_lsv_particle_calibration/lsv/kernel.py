"""Fast binned Nadaraya-Watson Gaussian kernel regression for E[v_t | S_t = S]."""

from __future__ import annotations

import numpy as np


def nadaraya_watson_binned(
    x_particles: np.ndarray,
    v_particles: np.ndarray,
    x_grid: np.ndarray,
    bandwidth: float,
    v_floor: float = 1e-5,
) -> tuple[np.ndarray, float]:
    """Estimate E[v | x] on `x_grid` using binned Nadaraya-Watson Gaussian kernel regression.
    Returns (cond_exp_v_on_grid, min_raw_cond_v).
    """
    m = len(x_grid)
    x_min = float(x_grid[0])
    x_max = float(x_grid[-1])
    dx = (x_max - x_min) / (m - 1)

    idx = np.clip(np.round((x_particles - x_min) / dx).astype(np.int64), 0, m - 1)
    counts = np.bincount(idx, minlength=m).astype(np.float64)
    sum_v = np.bincount(idx, weights=v_particles, minlength=m).astype(np.float64)

    # Gaussian kernel matrix K_ij = exp(-0.5 * ((x_i - x_j) / h)^2)
    diff = (x_grid[:, None] - x_grid[None, :]) / bandwidth
    k_mat = np.exp(-0.5 * diff * diff)

    num = k_mat @ sum_v
    den = k_mat @ counts
    # Fallback to global mean where kernel density is negligible
    global_mean = float(np.mean(v_particles))
    raw = np.where(den > 1e-12, num / np.maximum(den, 1e-12), global_mean)
    min_raw = float(np.min(raw))
    return np.maximum(raw, v_floor), min_raw
