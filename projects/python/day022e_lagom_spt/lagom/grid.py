"""Experimental grid definition (480 cells), explicit cell lookup, and parallel runner."""

from __future__ import annotations

import multiprocessing as mp
from dataclasses import dataclass

from lagom.market import PORTFOLIO_NAMES, simulate_cell_paths
from lagom.metrics import summarize_portfolio_metrics
from lagom.rng import FNV1A_OFFSET, derive_seed, fmt_fixed, fnv1a64_bytes

DEFAULT_SEED = 2026121123
PILOT_SEED = 2026121193
FULL_R = 500
TOTAL_CELLS = 480

N_GRID = (10, 25, 50, 100)
RHO_GRID = (0.0, 0.3, 0.6)
KAPPA_GRID = (-0.03, 0.0, 0.05, 0.15, 0.30)
HET_GRID = (False, True)
T_GRID = (2, 5, 10, 20)


@dataclass(frozen=True)
class CellSpec:
    cell_id: int
    n_stocks: int
    rho: float
    kappa: float
    heterogeneous: bool
    horizon_years: int
    n_paths: int


def build_full_grid(n_paths: int = FULL_R) -> list[CellSpec]:
    """Build exact 480-cell factorial grid."""
    cells: list[CellSpec] = []
    cid = 0
    for n in N_GRID:
        for rho in RHO_GRID:
            for kappa in KAPPA_GRID:
                for het in HET_GRID:
                    for t_yr in T_GRID:
                        cells.append(CellSpec(cid, n, rho, kappa, het, t_yr, n_paths))
                        cid += 1
    return cells


def build_small_grid() -> list[CellSpec]:
    """Build compact 12-cell grid for fast selftest & worker parity checks."""
    cells: list[CellSpec] = []
    cid = 0
    for n in (10, 25):
        for kappa in (-0.03, 0.0, 0.15):
            for het in (False, True):
                cells.append(CellSpec(cid, n, 0.0, kappa, het, 5, 40))
                cid += 1
    return cells


def find_cell_by_key(
    results: list[dict],
    n_stocks: int,
    rho: float,
    kappa: float,
    heterogeneous: bool,
    horizon_years: int,
) -> dict:
    """Exact tuple-key cell lookup (no float-tolerance matching)."""
    target = (int(n_stocks), round(float(rho), 4), round(float(kappa), 4), bool(heterogeneous), int(horizon_years))
    for r in results:
        sp = r["spec"]
        key = (int(sp.n_stocks), round(float(sp.rho), 4), round(float(sp.kappa), 4), bool(sp.heterogeneous), int(sp.horizon_years))
        if key == target:
            return r
    raise KeyError(f"Cell not found for exact key {target}")


def _run_cell_worker(args: tuple[CellSpec, int]) -> dict:
    spec, base_seed = args
    pseed = derive_seed(base_seed, spec.cell_id, tag=1)
    sim_out = simulate_cell_paths(
        n_stocks=spec.n_stocks,
        rho=spec.rho,
        kappa=spec.kappa,
        heterogeneous=spec.heterogeneous,
        horizon_years=spec.horizon_years,
        n_paths=spec.n_paths,
        path_seed=pseed,
        design_seed=base_seed,
    )
    metrics = summarize_portfolio_metrics(sim_out)
    return {"spec": spec, "metrics": metrics}


def run_grid(small_mode: bool = False, workers: int = 8, seed: int = DEFAULT_SEED, n_paths_override: int | None = None) -> list[dict]:
    """Run grid in parallel using spawn context and ordered cell_id merge."""
    specs = build_small_grid() if small_mode else build_full_grid(n_paths_override or FULL_R)
    tasks = [(sp, seed) for sp in specs]
    w = max(1, min(int(workers), len(tasks)))
    if w == 1:
        out = [_run_cell_worker(t) for t in tasks]
    else:
        ctx = mp.get_context("spawn")
        with ctx.Pool(processes=w) as pool:
            out = pool.map(_run_cell_worker, tasks)
    out.sort(key=lambda r: r["spec"].cell_id)
    return out


def compute_grid_checksum(results: list[dict]) -> str:
    """Compute canonical FNV-1a 64-bit checksum over ordered grid results."""
    h = FNV1A_OFFSET
    for r in results:
        sp: CellSpec = r["spec"]
        m = r["metrics"]
        parts = [
            str(sp.cell_id),
            str(sp.n_stocks),
            fmt_fixed(sp.rho, 2),
            fmt_fixed(sp.kappa, 2),
            "1" if sp.heterogeneous else "0",
            str(sp.horizon_years),
            str(sp.n_paths),
        ]
        for pname in PORTFOLIO_NAMES:
            pm = m[pname]
            parts.extend([
                fmt_fixed(pm["rel_growth_mean"], 6),
                fmt_fixed(pm["rel_growth_se"], 6),
                fmt_fixed(pm["rel_growth_prob_pos"], 6),
                fmt_fixed(pm["log_diversity_change_mean"], 6),
                fmt_fixed(pm["integrated_excess_growth_mean"], 6),
                fmt_fixed(pm["identity_residual_mean"], 6),
                fmt_fixed(pm["turnover_weekly_mean"], 6),
            ])
        line = ",".join(parts) + "\n"
        h = fnv1a64_bytes(line.encode("utf-8"), h)
    return f"{h:016x}"
