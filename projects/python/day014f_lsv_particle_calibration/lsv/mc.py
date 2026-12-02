"""Parallel Monte Carlo replicate runner using multiprocessing with deterministic index-ordered reduction."""

from __future__ import annotations

import multiprocessing as mp
import os
from typing import Any

# Ensure deterministic single-threaded BLAS inside worker processes
os.environ.setdefault("OMP_NUM_THREADS", "1")
os.environ.setdefault("OPENBLAS_NUM_THREADS", "1")

import math
import numpy as np

from lsv.exact import MATURITIES, STRIKES
from lsv.leverage import simulate_lsv_particles
from lsv.products import price_exotics_from_daily


def _eval_single_replicate(args: tuple) -> dict[str, Any]:
    (
        base_seed,
        tag_prefix,
        rep_idx,
        n_particles,
        t_max,
        steps_per_year,
        s0,
        r,
        q,
        v0,
        theta,
        kappa,
        xi,
        rho,
        eta,
        pure_heston,
        eval_exotics,
    ) = args

    n_steps = int(round(t_max * steps_per_year))
    mat_steps = [int(round(t * steps_per_year)) for t in MATURITIES if t <= t_max + 1e-9]
    res = simulate_lsv_particles(
        base_seed=base_seed,
        seed_tag=f"{tag_prefix}_rep_{rep_idx}",
        n_particles=n_particles,
        t_max=t_max,
        n_steps=n_steps,
        s0=s0,
        r=r,
        q=q,
        v0=v0,
        theta=theta,
        kappa=kappa,
        xi=xi,
        rho=rho,
        eta=eta,
        pure_heston=pure_heston,
        save_daily=eval_exotics,
        save_maturities_steps=mat_steps,
    )

    # Vanilla call surface (len(mat_steps) x len(STRIKES))
    vanilla = np.zeros((len(mat_steps), len(STRIKES)), dtype=np.float64)
    martingale_err = np.zeros(len(mat_steps), dtype=np.float64)
    for mi, t in enumerate([m for m in MATURITIES if m <= t_max + 1e-9]):
        s_t = res.s_paths[:, mi]
        disc = math.exp(-r * t)
        martingale_err[mi] = float(np.mean(s_t)) * math.exp(-(r - q) * t) - s0
        for ki, k in enumerate(STRIKES):
            vanilla[mi, ki] = float(np.mean(np.maximum(s_t - k, 0.0))) * disc

    # Log-contract identity at T = t_max: E[int L^2 v dt] vs 2 E[-ln(S_T / F_T)]
    s_end = res.s_paths[:, -1]
    f_end = s0 * math.exp((r - q) * t_max)
    log_lhs = float(np.mean(res.int_l2_v))
    log_rhs = float(2.0 * np.mean(-np.log(np.maximum(s_end / f_end, 1e-12))))
    int_v_mean = float(np.mean(res.int_v))

    exotics: dict[str, float] = {}
    if eval_exotics and res.s_daily is not None:
        exotics = price_exotics_from_daily(res.s_daily, r, q, s0, steps_per_year=steps_per_year)

    return {
        "rep_idx": rep_idx,
        "vanilla": vanilla,
        "martingale_err": martingale_err,
        "log_diff": log_lhs - log_rhs,
        "int_v_mean": int_v_mean,
        "max_leverage": res.max_leverage,
        "min_cond_v": res.min_cond_v,
        "clip_fraction": res.clip_fraction,
        "l_grid_final": res.l_grid_final,
        "x_grid": res.x_grid,
        "exotics": exotics,
    }


def run_replicates(
    base_seed: int,
    tag_prefix: str,
    n_reps: int,
    n_particles: int,
    t_max: float,
    steps_per_year: int,
    s0: float,
    r: float,
    q: float,
    v0: float,
    theta: float,
    kappa: float,
    xi: float,
    rho: float,
    eta: float,
    pure_heston: bool,
    eval_exotics: bool,
    workers: int,
) -> list[dict[str, Any]]:
    tasks = [
        (
            base_seed,
            tag_prefix,
            rep_idx,
            n_particles,
            t_max,
            steps_per_year,
            s0,
            r,
            q,
            v0,
            theta,
            kappa,
            xi,
            rho,
            eta,
            pure_heston,
            eval_exotics,
        )
        for rep_idx in range(n_reps)
    ]
    if workers <= 1 or n_reps <= 1:
        results = [_eval_single_replicate(t) for t in tasks]
    else:
        ctx = mp.get_context("spawn")
        with ctx.Pool(processes=workers) as pool:
            results = pool.map(_eval_single_replicate, tasks)
    # Deterministic index order
    results.sort(key=lambda d: d["rep_idx"])
    return results
