"""Experiment grid runner with deterministic multi-worker parity."""

from __future__ import annotations

import os
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass
import numpy as np

from phronesis.dual import andersen_broadie_upper
from phronesis.lsmc import simulate_gbm_antithetic, train_and_eval_lsmc
from phronesis.pde import bermudan_pde, bs_price
from phronesis.rng import make_rng


def _init_worker_env() -> None:
    os.environ["OMP_NUM_THREADS"] = "1"
    os.environ["OPENBLAS_NUM_THREADS"] = "1"
    os.environ["MKL_NUM_THREADS"] = "1"


@dataclass(frozen=True)
class TaskSpec:
    cell_id: int
    group: str
    contract: str
    S0: float
    K: float
    r: float
    sigma: float
    T: float
    M: int
    B: int
    n_train: int
    n_test: int
    n_outer: int
    n_inner: int
    is_call: bool
    R: int
    seed: int


def _run_single_cell(task: TaskSpec) -> dict[str, object]:
    pde_ref = bermudan_pde(
        task.S0, task.K, task.r, task.sigma, task.T, task.M, is_call=task.is_call, nx=801, n_sub=32
    )
    bs_ref = bs_price(task.S0, task.K, task.r, task.sigma, task.T, is_call=task.is_call)

    rep_in = np.empty(task.R, dtype=np.float64)
    rep_oos = np.empty(task.R, dtype=np.float64)
    rep_dual = np.empty(task.R, dtype=np.float64)
    rep_gap = np.empty(task.R, dtype=np.float64)

    for rep in range(task.R):
        rng_train = make_rng(task.seed, task.cell_id, rep, "train")
        rng_test = make_rng(task.seed, task.cell_id, rep, "test")
        rng_outer = make_rng(task.seed, task.cell_id, rep, "outer")
        rng_inner = make_rng(task.seed, task.cell_id, rep, "inner")

        paths_train = simulate_gbm_antithetic(
            task.S0, task.r, task.sigma, task.T, task.M, task.n_train, rng_train
        )
        paths_test = simulate_gbm_antithetic(
            task.S0, task.r, task.sigma, task.T, task.M, task.n_test, rng_test
        )
        paths_outer = simulate_gbm_antithetic(
            task.S0, task.r, task.sigma, task.T, task.M, task.n_outer, rng_outer
        )

        v_in, v_oos, coeffs = train_and_eval_lsmc(
            paths_train, paths_test, task.K, task.r, task.T, task.B, task.is_call
        )
        v_dual = andersen_broadie_upper(
            paths_outer,
            v_oos,
            coeffs,
            task.K,
            task.r,
            task.sigma,
            task.T,
            task.B,
            task.is_call,
            task.n_inner,
            rng_inner,
        )
        rep_in[rep] = v_in
        rep_oos[rep] = v_oos
        rep_dual[rep] = v_dual
        rep_gap[rep] = v_dual - v_oos

    n_rep = task.R
    se_in = float(np.std(rep_in, ddof=1) / np.sqrt(n_rep))
    se_oos = float(np.std(rep_oos, ddof=1) / np.sqrt(n_rep))
    se_dual = float(np.std(rep_dual, ddof=1) / np.sqrt(n_rep))
    se_gap = float(np.std(rep_gap, ddof=1) / np.sqrt(n_rep))

    return {
        "cell_id": task.cell_id,
        "group": task.group,
        "contract": task.contract,
        "S0": task.S0,
        "B": task.B,
        "n_train": task.n_train,
        "pde_ref": pde_ref,
        "bs_ref": bs_ref,
        "lsmc_insample": float(np.mean(rep_in)),
        "lsmc_oos": float(np.mean(rep_oos)),
        "dual_upper": float(np.mean(rep_dual)),
        "duality_gap": float(np.mean(rep_gap)),
        "insample_bias": float(np.mean(rep_in - rep_oos)),
        "se_in": se_in,
        "se_oos": se_oos,
        "se_dual": se_dual,
        "se_gap": se_gap,
        "rep_in": rep_in.tolist(),
        "rep_oos": rep_oos.tolist(),
        "rep_dual": rep_dual.tolist(),
        "rep_gap": rep_gap.tolist(),
    }


def build_tasks(small_mode: bool, seed: int = 2026121011) -> list[TaskSpec]:
    K, r, sigma, T, M = 40.0, 0.06, 0.20, 1.0, 10
    R = 8 if small_mode else 32
    n_train_std = 1000 if small_mode else 8000
    n_test = 2000 if small_mode else 16000
    n_outer = 64 if small_mode else 512
    n_inner = 32 if small_mode else 128

    tasks: list[TaskSpec] = []
    cid = 0
    # 1. Main grid: BERM_PUT S0 in {36, 40, 44} x B in {2, 3, 4, 6} (12 cells)
    for S0 in (36.0, 40.0, 44.0):
        for B in (2, 3, 4, 6):
            tasks.append(
                TaskSpec(
                    cid, "main", "BERM_PUT", S0, K, r, sigma, T, M, B,
                    n_train_std, n_test, n_outer, n_inner, False, R, seed,
                )
            )
            cid += 1

    # 2. Training sample sweep: S0=36, B=6, n_train in {250, 1000, 4000} (3 cells)
    for n_tr in (250, 1000, 4000):
        tasks.append(
            TaskSpec(
                cid, "ntrain_sweep", "BERM_PUT", 36.0, K, r, sigma, T, M, 6,
                n_tr, n_test, n_outer, n_inner, False, R, seed,
            )
        )
        cid += 1

    # 3. Placebo PLB_CALL: S0=40, B in {2, 6} (2 cells)
    for B in (2, 6):
        tasks.append(
            TaskSpec(
                cid, "placebo", "PLB_CALL", 40.0, K, r, sigma, T, M, B,
                n_train_std, n_test, n_outer, n_inner, True, R, seed,
            )
        )
        cid += 1

    return tasks


def run_grid(small_mode: bool, workers: int, seed: int = 2026121011) -> list[dict[str, object]]:
    tasks = build_tasks(small_mode, seed)
    if workers <= 1:
        results = [_run_single_cell(t) for t in tasks]
    else:
        with ProcessPoolExecutor(max_workers=workers, initializer=_init_worker_env) as ex:
            results = list(ex.map(_run_single_cell, tasks))
    results.sort(key=lambda d: int(d["cell_id"]))  # deterministic order
    return results


def compute_grid_checksum(cells: list[dict[str, object]]) -> str:
    h = 14695981039346656037
    prime = 1099511628211
    mask = 0xFFFFFFFFFFFFFFFF
    for c in cells:
        line = (
            f"{c['cell_id']}|{c['group']}|{c['contract']}|{c['S0']:.1f}|{c['B']}|{c['n_train']}|"
            f"{c['pde_ref']:.12e}|{c['lsmc_insample']:.12e}|{c['lsmc_oos']:.12e}|"
            f"{c['dual_upper']:.12e}|{c['duality_gap']:.12e}\n"
        ).encode("utf-8")
        for b in line:
            h = ((h ^ b) * prime) & mask
    return f"0x{h:016x}"
