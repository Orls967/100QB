"""Parallel experiment grid (90 nontrivial + 90 placebo cells, R=400) for Isegoria."""

from __future__ import annotations

import multiprocessing as mp
from dataclasses import asdict, dataclass
import numpy as np

from .kyle_closed import solve_kyle_closed
from .kyle_independent import solve_kyle_independent
from .kyle_mc import simulate_kyle_mc
from .kyle_recursion import solve_kyle_recursion
from .rng import fmt_float, fnv1a_64_bytes

N_GRID: tuple[int, ...] = (1, 2, 3, 4, 6, 8, 12, 16, 24, 32)
SIGMA0_GRID: tuple[float, ...] = (0.25, 1.0, 4.0)
SIGMA_U_GRID: tuple[float, ...] = (0.5, 1.0, 2.0)
DEFAULT_REPS = 400
DEFAULT_SEED = 2026121101


@dataclass(frozen=True)
class GridSpec:
    cell_id: int
    crn_id: int
    n_auctions: int
    sigma0: float
    sigma_u: float
    placebo: bool
    n_reps: int
    base_seed: int


@dataclass(frozen=True)
class CellResult:
    cell_id: int
    crn_id: int
    n_auctions: int
    sigma0: float
    sigma_u: float
    placebo: bool
    n_reps: int
    lambda_inf: float
    lambda_first: float
    lambda_last: float
    max_rel_lambda_err: float
    last_rel_lambda_err: float
    beta_first: float
    sigma_n: float
    sigma_n_norm: float
    soc_min: float
    theory_profit: float
    mc_insider_profit: float
    mc_insider_se: float
    mc_mm_profit: float
    mc_mm_se: float
    mc_noise_loss: float
    mc_noise_se: float
    mc_var_p_final: float
    mc_var_p_se: float
    mc_var_residual: float
    closed_err: float | None
    indep_err: float | None


def build_grid_specs(small_mode: bool = False, base_seed: int = DEFAULT_SEED) -> list[GridSpec]:
    """Build deterministic grid of (nontrivial + placebo) cells."""
    n_vals = (1, 2, 4, 8) if small_mode else N_GRID
    s0_vals = (1.0,) if small_mode else SIGMA0_GRID
    su_vals = (1.0,) if small_mode else SIGMA_U_GRID
    reps = 40 if small_mode else DEFAULT_REPS

    base_cells: list[tuple[int, float, float]] = []
    for n_val in n_vals:
        for s0 in s0_vals:
            for su in su_vals:
                base_cells.append((n_val, s0, su))

    specs: list[GridSpec] = []
    # First half: nontrivial control cells (cell_id = 0..M-1)
    for idx, (n_val, s0, su) in enumerate(base_cells):
        specs.append(
            GridSpec(
                cell_id=idx,
                crn_id=idx,
                n_auctions=n_val,
                sigma0=s0,
                sigma_u=su,
                placebo=False,
                n_reps=reps,
                base_seed=base_seed,
            )
        )
    # Second half: placebo cells sharing exact crn_id with control
    offset = len(base_cells)
    for idx, (n_val, s0, su) in enumerate(base_cells):
        specs.append(
            GridSpec(
                cell_id=offset + idx,
                crn_id=idx,
                n_auctions=n_val,
                sigma0=s0,
                sigma_u=su,
                placebo=True,
                n_reps=reps,
                base_seed=base_seed,
            )
        )
    return specs


def _run_single_cell(spec: GridSpec) -> CellResult:
    rec = solve_kyle_recursion(spec.n_auctions, spec.sigma0, spec.sigma_u)
    lambda_inf = float(np.sqrt(spec.sigma0) / spec.sigma_u)

    closed_err: float | None = None
    if not spec.placebo and spec.n_auctions == 1:
        cl = solve_kyle_closed(spec.sigma0, spec.sigma_u)
        closed_err = float(
            max(
                abs(rec.betas[0] - cl.beta),
                abs(rec.lambdas[0] - cl.lam),
                abs(rec.expected_profit - cl.expected_profit),
                abs(rec.sigmas[-1] - cl.sigma1),
            )
        )

    indep_err: float | None = None
    if not spec.placebo and spec.n_auctions in (1, 2, 4, 8):
        ind = solve_kyle_independent(spec.n_auctions, spec.sigma0, spec.sigma_u)
        indep_err = float(
            max(
                float(np.max(np.abs(rec.lambdas - ind.lambdas))),
                float(np.max(np.abs(rec.betas - ind.betas))),
                float(np.max(np.abs(rec.sigmas - ind.sigmas))),
                abs(rec.expected_profit - ind.expected_profit),
            )
        )

    mc = simulate_kyle_mc(
        n_auctions=spec.n_auctions,
        sigma0=spec.sigma0,
        sigma_u=spec.sigma_u,
        lambdas=rec.lambdas,
        betas=rec.betas,
        n_reps=spec.n_reps,
        base_seed=spec.base_seed,
        cell_id=spec.crn_id,
        placebo=spec.placebo,
    )

    rel_errs = np.abs(rec.lambdas - lambda_inf) / lambda_inf
    max_rel = float(np.max(rel_errs))
    last_rel = float(rel_errs[-1])

    return CellResult(
        cell_id=spec.cell_id,
        crn_id=spec.crn_id,
        n_auctions=spec.n_auctions,
        sigma0=spec.sigma0,
        sigma_u=spec.sigma_u,
        placebo=spec.placebo,
        n_reps=spec.n_reps,
        lambda_inf=lambda_inf,
        lambda_first=float(rec.lambdas[0]),
        lambda_last=float(rec.lambdas[-1]),
        max_rel_lambda_err=max_rel,
        last_rel_lambda_err=last_rel,
        beta_first=float(rec.betas[0]),
        sigma_n=float(rec.sigmas[-1]),
        sigma_n_norm=float(rec.sigmas[-1] / spec.sigma0),
        soc_min=rec.soc_min,
        theory_profit=rec.expected_profit,
        mc_insider_profit=mc.mean_insider_profit,
        mc_insider_se=mc.se_insider_profit,
        mc_mm_profit=mc.mean_mm_profit,
        mc_mm_se=mc.se_mm_profit,
        mc_noise_loss=mc.mean_noise_loss,
        mc_noise_se=mc.se_noise_loss,
        mc_var_p_final=mc.var_p_final,
        mc_var_p_se=mc.se_var_p_final,
        mc_var_residual=mc.var_residual_final,
        closed_err=closed_err,
        indep_err=indep_err,
    )


def _worker_batch(specs: list[GridSpec]) -> list[CellResult]:
    return [_run_single_cell(s) for s in specs]


def run_grid(small_mode: bool = False, workers: int = 4, seed: int = DEFAULT_SEED) -> list[CellResult]:
    """Execute the experiment grid using multiprocessing spawn and deterministic cell_id ordering."""
    specs = build_grid_specs(small_mode=small_mode, base_seed=seed)
    w_count = max(1, min(workers, len(specs)))

    if w_count == 1:
        results = _worker_batch(specs)
    else:
        slices: list[list[GridSpec]] = [[] for _ in range(w_count)]
        for idx, sp in enumerate(specs):
            slices[idx % w_count].append(sp)
        ctx = mp.get_context("spawn")
        with ctx.Pool(processes=w_count) as pool:
            nested = pool.map(_worker_batch, slices)
        results = [item for sub in nested for item in sub]

    results.sort(key=lambda c: c.cell_id)
    return results


CSV_HEADER = (
    "cell_id,crn_id,n_auctions,sigma0,sigma_u,placebo,n_reps,"
    "lambda_inf,lambda_first,lambda_last,max_rel_lambda_err,last_rel_lambda_err,"
    "beta_first,sigma_n,sigma_n_norm,soc_min,theory_profit,"
    "mc_insider_profit,mc_insider_se,mc_mm_profit,mc_mm_se,"
    "mc_noise_loss,mc_noise_se,mc_var_p_final,mc_var_p_se,mc_var_residual"
)


def format_grid_csv(cells: list[CellResult]) -> str:
    """Format canonical deterministic CSV for grid.csv.gz and FNV-1a checksum."""
    lines = [CSV_HEADER]
    for c in cells:
        row = ",".join(
            [
                str(c.cell_id),
                str(c.crn_id),
                str(c.n_auctions),
                fmt_float(c.sigma0, 4),
                fmt_float(c.sigma_u, 4),
                "1" if c.placebo else "0",
                str(c.n_reps),
                fmt_float(c.lambda_inf, 10),
                fmt_float(c.lambda_first, 10),
                fmt_float(c.lambda_last, 10),
                fmt_float(c.max_rel_lambda_err, 10),
                fmt_float(c.last_rel_lambda_err, 10),
                fmt_float(c.beta_first, 10),
                fmt_float(c.sigma_n, 10),
                fmt_float(c.sigma_n_norm, 10),
                fmt_float(c.soc_min, 10),
                fmt_float(c.theory_profit, 10),
                fmt_float(c.mc_insider_profit, 10),
                fmt_float(c.mc_insider_se, 10),
                fmt_float(c.mc_mm_profit, 10),
                fmt_float(c.mc_mm_se, 10),
                fmt_float(c.mc_noise_loss, 10),
                fmt_float(c.mc_noise_se, 10),
                fmt_float(c.mc_var_p_final, 10),
                fmt_float(c.mc_var_p_se, 10),
                fmt_float(c.mc_var_residual, 10),
            ]
        )
        lines.append(row)
    return "\n".join(lines) + "\n"


def compute_grid_checksum(cells: list[CellResult]) -> str:
    """Compute bit-exact 64-bit FNV-1a checksum over canonical CSV bytes."""
    return fnv1a_64_bytes(format_grid_csv(cells).encode("utf-8"))


def cell_to_dict(c: CellResult) -> dict[str, object]:
    return asdict(c)
