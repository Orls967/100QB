"""Guyon-Henry-Labordere particle calibration and LSV path simulation."""

from __future__ import annotations

import math
from dataclasses import dataclass
import numpy as np

from lsv.kernel import nadaraya_watson_binned
from lsv.pde import target_local_vol
from lsv.qe import qe_step
from lsv.rng import make_rng


@dataclass
class LSVSimResult:
    s_paths: np.ndarray  # shape (N, len(save_steps)) or terminal/monitored
    s_daily: np.ndarray | None  # daily spots if requested for exotics
    int_l2_v: np.ndarray  # integral_0^T L^2 v dt per particle
    int_v: np.ndarray  # integral_0^T v dt per particle
    max_leverage: float
    min_cond_v: float
    clip_fraction: float
    l_grid_final: np.ndarray
    x_grid: np.ndarray


def simulate_lsv_particles(
    base_seed: int,
    seed_tag: int | str,
    n_particles: int,
    t_max: float,
    n_steps: int,
    s0: float,
    r: float,
    q: float,
    v0: float,
    theta: float,
    kappa: float,
    xi: float,
    rho: float,
    eta: float,
    pure_heston: bool = False,
    save_daily: bool = False,
    save_maturities_steps: list[int] | None = None,
    l_clip_max: float = 5.0,
) -> LSVSimResult:
    """Run Guyon-Henry-Labordere particle calibration (or pure Heston if pure_heston=True)
    and return simulated paths + diagnostics.
    """
    rng = make_rng(base_seed, seed_tag)
    dt = t_max / n_steps
    sqrt_dt = math.sqrt(dt)
    xi_eff = xi if pure_heston else eta * xi
    rho_perp = math.sqrt(max(1.0 - rho * rho, 0.0))

    x = np.full(n_particles, math.log(s0), dtype=np.float64)
    v = np.full(n_particles, v0, dtype=np.float64)
    int_l2_v = np.zeros(n_particles, dtype=np.float64)
    int_v = np.zeros(n_particles, dtype=np.float64)

    x_grid = np.linspace(math.log(s0) - 1.5, math.log(s0) + 1.5, 201)
    s_grid = np.exp(x_grid)

    s_daily = np.empty((n_particles, n_steps + 1), dtype=np.float64) if save_daily else None
    if s_daily is not None:
        s_daily[:, 0] = s0

    save_set = set(save_maturities_steps) if save_maturities_steps else set()
    saved_cols: list[np.ndarray] = []

    max_lev = 0.0
    min_cond_v = float("inf")
    clip_hits = 0
    total_evals = 0
    l_grid_last = np.ones_like(x_grid)

    for step in range(n_steps):
        t_cur = step * dt
        if pure_heston:
            l_particles = np.ones(n_particles, dtype=np.float64)
            l_grid_last = np.ones_like(x_grid)
        elif eta == 0.0 and xi_eff == 0.0:
            # Exact pure local volatility limit: L^2 * v == sigma_loc^2 identically
            s_cur = np.exp(x)
            sig_loc = target_local_vol(s_cur, t_cur, s0=s0)
            l_particles = sig_loc / np.sqrt(np.maximum(v, 1e-12))
            l_grid_last = target_local_vol(s_grid, t_cur, s0=s0) / math.sqrt(max(theta, 1e-12))
        else:
            x_std = float(np.std(x))
            h = max(1.2 * x_std * (n_particles ** (-0.2)), 0.03)
            cond_v_grid, m_raw = nadaraya_watson_binned(x, v, x_grid, h, v_floor=1e-5)
            if m_raw < min_cond_v:
                min_cond_v = m_raw
            sig_loc_grid = target_local_vol(s_grid, t_cur, s0=s0)
            l_raw_grid = sig_loc_grid / np.sqrt(cond_v_grid)
            l_clipped_grid = np.clip(l_raw_grid, 0.05, l_clip_max)
            l_grid_last = l_clipped_grid
            l_particles = np.interp(x, x_grid, l_clipped_grid)
            clip_hits += int(np.sum((l_raw_grid < 0.05) | (l_raw_grid > l_clip_max)))
            total_evals += len(l_raw_grid)

        max_lev = max(max_lev, float(np.max(l_particles)))

        # Correlated random draws: u_var for QE variance, z_perp for independent spot shock
        u_var = rng.random(n_particles)
        z_perp = rng.standard_normal(n_particles)

        v_next = qe_step(v, dt, kappa, theta, xi_eff, u_var)
        v_mid = 0.5 * (v + v_next)
        l2_v = (l_particles * l_particles) * v_mid
        int_l2_v += l2_v * dt
        int_v += v_mid * dt

        if xi_eff > 1e-12:
            m_qe = theta + (v - theta) * math.exp(-kappa * dt)
            dw2 = (v_next - m_qe) / xi_eff
            dx_vol = l_particles * (rho * dw2 + rho_perp * np.sqrt(np.maximum(v_mid, 0.0)) * sqrt_dt * z_perp)
        else:
            dx_vol = l_particles * np.sqrt(np.maximum(v_mid, 0.0)) * sqrt_dt * z_perp
        x = x + (r - q) * dt - 0.5 * l2_v * dt + dx_vol
        v = v_next

        if s_daily is not None:
            s_daily[:, step + 1] = np.exp(x)
        if (step + 1) in save_set:
            saved_cols.append(np.exp(x))

    if saved_cols:
        s_paths = np.column_stack(saved_cols)
    else:
        s_paths = np.exp(x)[:, None]

    clip_frac = float(clip_hits / total_evals) if total_evals > 0 else 0.0
    if not math.isfinite(min_cond_v):
        min_cond_v = float(theta)

    return LSVSimResult(
        s_paths=s_paths,
        s_daily=s_daily,
        int_l2_v=int_l2_v,
        int_v=int_v,
        max_leverage=max_lev,
        min_cond_v=min_cond_v,
        clip_fraction=clip_frac,
        l_grid_final=l_grid_last,
        x_grid=x_grid,
    )
