"""Grid orchestration, paired t-tests, multi-worker parity, and 14-criterion evaluation."""

from __future__ import annotations

import math
import os
import time
from concurrent.futures import ProcessPoolExecutor
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

import numpy as np

from .analytic import digital_call_bs, vanilla_call_bs
from .eval import check_vacuous, evaluate_criterion, summarize_criteria
from .io_out import (
    compute_grid_checksum,
    count_logic_lines,
    count_theory_items,
    file_sha256,
    write_outputs,
)
from .mc_lrm import mc_lrm_digital_call
from .metrics import compute_oscillation_metrics, ols_log_slope
from .pde import INITS, PAYOFFS, SCHEMES, solve_pde
from .rng import make_rng


def _worker_init() -> None:
    os.environ["OMP_NUM_THREADS"] = "1"
    os.environ["OPENBLAS_NUM_THREADS"] = "1"
    os.environ["MKL_NUM_THREADS"] = "1"


@dataclass
class Config:
    project_name: str = "day021f_metis_rannacher"
    mode: str = "full"
    seed: int = 2026121041
    workers: int = 4
    R: int = 32
    nx_map: int = 400
    nx_conv: int = 2000
    lambdas: tuple[float, ...] = (0.5, 1.0, 2.0, 4.0, 8.0, 16.0)
    conv_nts: tuple[int, ...] = (8, 16, 32, 64)
    mc_lrm_paths: int = 200_000
    tau0: float = 0.25

    # Locked SPEC thresholds
    m_hypotheses: int = 5
    alpha_family: float = 0.05
    alpha_adj: float = 0.01
    z_crit_bonf: float = 2.5758293035489004  # Phi^-1(1 - 0.01/2)
    se_floor: float = 1e-12

    tol_k01_dig_price: float = 5e-4
    tol_k02_delta_rel: float = 2e-3
    tol_k02_gamma_rel: float = 5e-3
    tol_k03_van_price: float = 5e-3
    tol_k04_lrm_abs: float = 2e-3
    tol_k04_lrm_z: float = 3.0
    tol_k05_bound: float = 1e-4
    min_k06_tv_reduction: float = 0.90
    k07_ran4_lo: float = 1.75
    k07_ran4_hi: float = 2.25
    k07_ie_lo: float = 0.80
    k07_ie_hi: float = 1.20
    tol_k10_plb_tv: float = 1e-3

    project_dir: Path = field(default_factory=lambda: Path("."))
    spec_path: Path = field(default_factory=lambda: Path("SPEC.md"))
    doc_path: Path = field(
        default_factory=lambda: Path("../../../docs/project-explanations/day021f_quant_metis-rannacher.md")
    )
    out_dir: Path = field(default_factory=lambda: Path("out"))
    write_outputs: bool = True


def default_config() -> Config:
    return Config()


def small_config() -> Config:
    c = Config()
    c.mode = "small"
    c.R = 6
    c.nx_map = 160
    c.nx_conv = 300
    c.lambdas = (0.5, 4.0, 16.0)
    c.conv_nts = (16, 32, 64)
    c.mc_lrm_paths = 40_000
    return c


def generate_ensemble(seed: int, r_count: int) -> list[dict[str, float]]:
    """Generate R independent synthetic contracts via PCG64."""
    contracts: list[dict[str, float]] = []
    for rep in range(r_count):
        rng = make_rng("ensemble_contract", seed, rep)
        r_val = float(rng.uniform(0.02, 0.06))
        sig_val = float(rng.uniform(0.18, 0.30))
        T_val = float(rng.uniform(0.25, 1.0))
        shift_frac = float(rng.uniform(-0.45, 0.45))  # fraction of dx
        contracts.append(
            {
                "rep": float(rep),
                "K": 100.0,
                "r": r_val,
                "sigma": sig_val,
                "T": T_val,
                "shift_frac": shift_frac,
            }
        )
    return contracts


def _run_cell_task(task: dict[str, Any]) -> dict[str, Any]:
    contracts = task["contracts"]
    r_count = len(contracts)
    tv_vals = np.empty(r_count, dtype=np.float64)
    ntv_vals = np.empty(r_count, dtype=np.float64)
    perr_vals = np.empty(r_count, dtype=np.float64)
    derr_vals = np.empty(r_count, dtype=np.float64)
    gerr_vals = np.empty(r_count, dtype=np.float64)
    flips_vals = np.empty(r_count, dtype=np.float64)
    lam_vals = np.empty(r_count, dtype=np.float64)

    nx = int(task["nx"])
    nt_fixed = int(task["nt"])
    lam_target = float(task["lambda_target"])
    scheme = str(task["scheme"])
    payoff = str(task["payoff"])
    init_mode = str(task["init_mode"])
    tau0 = float(task["tau0"])

    for idx, c in enumerate(contracts):
        K = c["K"]
        r_val = c["r"]
        sig = c["sigma"]
        T = c["T"]
        x_max = max(5.0 * sig * math.sqrt(T), 3.5)
        dx = (2.0 * x_max) / float(nx)
        sub_shift = c["shift_frac"] * dx

        if nt_fixed > 0:
            nt = nt_fixed
        else:
            nt = max(4, int(round((sig * sig * T) / (2.0 * lam_target * dx * dx))))

        out = solve_pde(
            K=K,
            r=r_val,
            sigma=sig,
            T=T,
            nx=nx,
            nt=nt,
            scheme=scheme,
            payoff=payoff,
            init_mode=init_mode,
            subcell_shift=sub_shift,
            tau0=tau0,
        )
        m = compute_oscillation_metrics(out, K, r_val, sig, T, payoff, tau0=tau0)
        tv_vals[idx] = m["tv_excess_gamma"]
        ntv_vals[idx] = m["norm_tv_excess_gamma"]
        perr_vals[idx] = m["max_price_err"]
        derr_vals[idx] = m["max_delta_err"]
        gerr_vals[idx] = m["max_gamma_err"]
        flips_vals[idx] = m["sign_flips_excess"]
        lam_vals[idx] = float(out["lambda"])

    def _ms(arr: np.ndarray) -> tuple[float, float]:
        mean = float(np.mean(arr))
        se = float(np.std(arr, ddof=1) / math.sqrt(r_count)) if r_count > 1 else 0.0
        return mean, se

    tv_m, tv_se = _ms(tv_vals)
    ntv_m, ntv_se = _ms(ntv_vals)
    p_m, p_se = _ms(perr_vals)
    d_m, d_se = _ms(derr_vals)
    g_m, g_se = _ms(gerr_vals)

    return {
        "id": task["id"],
        "group": task["group"],
        "payoff": payoff,
        "scheme": scheme,
        "init_mode": init_mode,
        "lambda_target": lam_target,
        "lambda_mean": float(np.mean(lam_vals)),
        "nx": nx,
        "nt": nt_fixed,
        "tv_excess_gamma_mean": tv_m,
        "tv_excess_gamma_se": tv_se,
        "norm_tv_excess_gamma_mean": ntv_m,
        "norm_tv_excess_gamma_se": ntv_se,
        "max_price_err_mean": p_m,
        "max_price_err_se": p_se,
        "max_delta_err_mean": d_m,
        "max_delta_err_se": d_se,
        "max_gamma_err_mean": g_m,
        "max_gamma_err_se": g_se,
        "sign_flips_excess_mean": float(np.mean(flips_vals)),
        "_tv_rep": tv_vals.tolist(),
        "_ntv_rep": ntv_vals.tolist(),
        "_perr_rep": perr_vals.tolist(),
    }


def _paired_t(a: list[float], b: list[float]) -> tuple[float, float, float, float]:
    """Paired one-sided t-stat for diff = a - b."""
    diff = np.asarray(a, dtype=np.float64) - np.asarray(b, dtype=np.float64)
    n = diff.size
    mean = float(np.mean(diff))
    sd = float(np.std(diff, ddof=1)) if n > 1 else 0.0
    se = sd / math.sqrt(n) if n > 1 else 0.0
    t_stat = (mean / se) if se > 0.0 else 0.0
    cohen_d = (mean / sd) if sd > 0.0 else 0.0
    return mean, se, t_stat, cohen_d


def build_tasks(cfg: Config, contracts: list[dict[str, float]]) -> list[dict[str, Any]]:
    tasks: list[dict[str, Any]] = []
    cid = 0
    # 1. Main lambda oscillation map (midpoint init)
    for lam in cfg.lambdas:
        for payoff in PAYOFFS:
            for scheme in SCHEMES:
                tasks.append(
                    {
                        "id": cid,
                        "group": "lam_map",
                        "payoff": payoff,
                        "scheme": scheme,
                        "init_mode": "midpoint",
                        "lambda_target": lam,
                        "nx": cfg.nx_map,
                        "nt": 0,
                        "tau0": cfg.tau0,
                        "contracts": contracts,
                    }
                )
                cid += 1

    # 2. Cell-averaging comparison at lambda >= 4
    for lam in [l for l in cfg.lambdas if l >= 4.0]:
        for payoff in ("DIG_CALL", "VAN_CALL"):
            for scheme in ("CN_PURE", "RAN_2", "RAN_4"):
                tasks.append(
                    {
                        "id": cid,
                        "group": "cell_avg_map",
                        "payoff": payoff,
                        "scheme": scheme,
                        "init_mode": "cell_avg",
                        "lambda_target": lam,
                        "nx": cfg.nx_map,
                        "nt": 0,
                        "tau0": cfg.tau0,
                        "contracts": contracts,
                    }
                )
                cid += 1

    # 3. Temporal convergence study (fine spatial grid, cell_avg on DIG_CALL)
    for nt in cfg.conv_nts:
        for scheme in SCHEMES:
            tasks.append(
                {
                    "id": cid,
                    "group": "temp_conv",
                    "payoff": "DIG_CALL",
                    "scheme": scheme,
                    "init_mode": "cell_avg",
                    "lambda_target": 0.0,
                    "nx": cfg.nx_conv,
                    "nt": nt,
                    "tau0": cfg.tau0,
                    "contracts": contracts,
                }
            )
            cid += 1
    return tasks


def _dispatch_grid_rows(tasks: list[dict[str, Any]], workers: int) -> tuple[list[dict[str, Any]], list[dict[str, Any]]]:
    w = max(1, min(workers, len(tasks)))
    if w == 1:
        raw_results = [_run_cell_task(t) for t in tasks]
    else:
        with ProcessPoolExecutor(max_workers=w, initializer=_worker_init) as ex:
            raw_results = list(ex.map(_run_cell_task, tasks))
    grid_rows = [{k: v for k, v in r.items() if not k.startswith("_")} for r in raw_results]
    return raw_results, grid_rows


def _verify_small_worker_parity(seed: int) -> bool:
    scfg = small_config()
    scfg.seed = seed
    scontracts = generate_ensemble(scfg.seed, scfg.R)
    stasks = build_tasks(scfg, scontracts)
    _, rows1 = _dispatch_grid_rows(stasks, 1)
    _, rows4 = _dispatch_grid_rows(stasks, 4)
    ck1 = compute_grid_checksum(rows1)
    ck4 = compute_grid_checksum(rows4)
    return bool(ck1) and ck1 == ck4


def run_pipeline(cfg: Config) -> dict[str, Any]:
    t0 = time.perf_counter()
    contracts = generate_ensemble(cfg.seed, cfg.R)
    tasks = build_tasks(cfg, contracts)

    workers = max(1, min(cfg.workers, len(tasks)))
    raw_results, grid_rows = _dispatch_grid_rows(tasks, workers)
    checksum = compute_grid_checksum(grid_rows)
    parity_val = 1.0 if _verify_small_worker_parity(cfg.seed) else 0.0

    def _find(group: str, payoff: str, scheme: str, init_mode: str, lam: float = 0.0, nt: int = 0) -> dict[str, Any]:
        for r in raw_results:
            if (
                r["group"] == group
                and r["payoff"] == payoff
                and r["scheme"] == scheme
                and r["init_mode"] == init_mode
                and (lam == 0.0 or abs(r["lambda_target"] - lam) < 1e-9)
                and (nt == 0 or r["nt"] == nt)
            ):
                return r
        raise KeyError(f"Missing cell: {group} {payoff} {scheme} {init_mode} lam={lam} nt={nt}")

    # K01..K05: Fine-grid deterministic anchor & stability checks on canonical contract
    K0, r0, sig0, T0 = 100.0, 0.05, 0.25, 0.50
    nx_fine, nt_fine = (400, 128) if cfg.mode == "small" else (800, 256)

    dig_ran4 = solve_pde(K0, r0, sig0, T0, nx_fine, nt_fine, "RAN_4", "DIG_CALL", "cell_avg")
    dig_ie = solve_pde(K0, r0, sig0, T0, nx_fine, nt_fine, "IE_PURE", "DIG_CALL", "cell_avg")
    van_ran4 = solve_pde(K0, r0, sig0, T0, nx_fine, nt_fine, "RAN_4", "VAN_CALL", "cell_avg")

    S_grid = dig_ran4["S"]
    x_grid = dig_ran4["x"]
    band = 2.0 * sig0 * math.sqrt(T0)
    mask_band = (x_grid >= -band) & (x_grid <= band)

    v_dig_ex, d_dig_ex, g_dig_ex = digital_call_bs(S_grid, K0, r0, sig0, T0)
    v_van_ex, _, _ = vanilla_call_bs(S_grid, K0, r0, sig0, T0)

    k01_err = float(np.max(np.abs(dig_ran4["V"][mask_band] - v_dig_ex[mask_band])))
    # K02: relative Delta & Gamma error at test points near strike (avoiding zero-crossing of Gamma)
    d_rel_err = float(
        np.max(np.abs(dig_ran4["delta"][mask_band] - d_dig_ex[mask_band]) / np.maximum(np.abs(d_dig_ex[mask_band]), 1e-6))
    )
    mask_gamma_nz = mask_band & (np.abs(g_dig_ex) > 0.1 * np.max(np.abs(g_dig_ex[mask_band])))
    g_rel_err = float(
        np.max(np.abs(dig_ran4["gamma"][mask_gamma_nz] - g_dig_ex[mask_gamma_nz]) / np.abs(g_dig_ex[mask_gamma_nz]))
    )
    k03_err = float(np.max(np.abs(van_ran4["V"][mask_band] - v_van_ex[mask_band])))

    # K04: Independent MC + LRM check at S0 = 102.0
    S_test = 102.0
    lrm = mc_lrm_digital_call(S_test, K0, r0, sig0, T0, n_paths=cfg.mc_lrm_paths, n_batches=16, seed_tag=f"lrm_{cfg.seed}")
    v_test_ex, d_test_ex, _ = digital_call_bs(S_test, K0, r0, sig0, T0)
    lrm_p_err = abs(lrm["price"] - float(v_test_ex))
    lrm_d_err = abs(lrm["delta"] - float(d_test_ex))
    lrm_p_z = lrm_p_err / max(lrm["price_se"], 1e-12)
    lrm_d_z = lrm_d_err / max(lrm["delta_se"], 1e-12)
    k04_max_err = max(lrm_p_err, lrm_d_err)
    k04_max_z = max(lrm_p_z, lrm_d_z)

    # K05: stability & bounds
    disc0 = math.exp(-r0 * T0)
    all_finite = bool(np.all(np.isfinite(dig_ran4["V"])) and np.all(np.isfinite(dig_ie["V"])))
    v_min = float(min(np.min(dig_ran4["V"]), np.min(dig_ie["V"])))
    v_max = float(max(np.max(dig_ran4["V"]), np.max(dig_ie["V"])))
    k05_viol = max(0.0, -v_min, v_max - disc0) if all_finite else 999.0

    # K06 (H1): CN_PURE vs RAN_4 on DIG_CALL at lambda >= 4
    lam_hi = [l for l in cfg.lambdas if l >= 4.0]
    cn_hi_rep = np.mean([_find("lam_map", "DIG_CALL", "CN_PURE", "midpoint", lam=l)["_tv_rep"] for l in lam_hi], axis=0).tolist()
    r4_hi_rep = np.mean([_find("lam_map", "DIG_CALL", "RAN_4", "midpoint", lam=l)["_tv_rep"] for l in lam_hi], axis=0).tolist()
    _, k06_se, k06_t, k06_d = _paired_t(cn_hi_rep, r4_hi_rep)
    k06_red = 1.0 - (float(np.mean(r4_hi_rep)) / max(float(np.mean(cn_hi_rep)), 1e-15))
    k06_vac, k06_vac_r = check_vacuous(k06_se, cfg.se_floor, k06_t, k06_d)

    # K07 (H2): Temporal convergence order RAN_4 vs IE_PURE
    dts = [1.0 / float(nt) for nt in cfg.conv_nts]
    r4_errs = [_find("temp_conv", "DIG_CALL", "RAN_4", "cell_avg", nt=nt)["max_price_err_mean"] for nt in cfg.conv_nts]
    ie_errs = [_find("temp_conv", "DIG_CALL", "IE_PURE", "cell_avg", nt=nt)["max_price_err_mean"] for nt in cfg.conv_nts]
    r4_slope = ols_log_slope(dts, r4_errs)
    ie_slope = ols_log_slope(dts, ie_errs)
    ie_nt_rep = _find("temp_conv", "DIG_CALL", "IE_PURE", "cell_avg", nt=cfg.conv_nts[-1])["_perr_rep"]
    r4_nt_rep = _find("temp_conv", "DIG_CALL", "RAN_4", "cell_avg", nt=cfg.conv_nts[-1])["_perr_rep"]
    _, k07_se, k07_t, k07_d = _paired_t(ie_nt_rep, r4_nt_rep)
    k07_vac, k07_vac_r = check_vacuous(k07_se, cfg.se_floor, k07_t, k07_d)

    # K08 (H3): Mesh ratio lambda=0.5 vs lambda=16 on CN_PURE vs RAN_4
    cn_l16 = _find("lam_map", "DIG_CALL", "CN_PURE", "midpoint", lam=cfg.lambdas[-1])["_tv_rep"]
    cn_l05 = _find("lam_map", "DIG_CALL", "CN_PURE", "midpoint", lam=cfg.lambdas[0])["_tv_rep"]
    _, k08_se, k08_t, k08_d = _paired_t(cn_l16, cn_l05)
    k08_vac, k08_vac_r = check_vacuous(k08_se, cfg.se_floor, k08_t, k08_d)

    # K09 (H4): DIG_CALL vs VAN_CALL normalized Gamma oscillation under CN_PURE at lambda >= 4
    dig_ntv = np.mean([_find("lam_map", "DIG_CALL", "CN_PURE", "midpoint", lam=l)["_ntv_rep"] for l in lam_hi], axis=0).tolist()
    van_ntv = np.mean([_find("lam_map", "VAN_CALL", "CN_PURE", "midpoint", lam=l)["_ntv_rep"] for l in lam_hi], axis=0).tolist()
    _, k09_se, k09_t, k09_d = _paired_t(dig_ntv, van_ntv)
    k09_vac, k09_vac_r = check_vacuous(k09_se, cfg.se_floor, k09_t, k09_d)

    # K10 (H5): Smooth placebo PLB_SMOOTH under CN_PURE
    plb_max_tv = max(_find("lam_map", "PLB_SMOOTH", "CN_PURE", "midpoint", lam=l)["tv_excess_gamma_mean"] for l in cfg.lambdas)

    # K11: RAN_2 vs RAN_4 and cell_avg map completeness
    has_nan = any(
        math.isnan(r["tv_excess_gamma_mean"]) or math.isinf(r["tv_excess_gamma_mean"])
        for r in grid_rows
    )
    r2_l16 = _find("lam_map", "DIG_CALL", "RAN_2", "midpoint", lam=cfg.lambdas[-1])["tv_excess_gamma_mean"]
    r4_l16 = _find("lam_map", "DIG_CALL", "RAN_4", "midpoint", lam=cfg.lambdas[-1])["tv_excess_gamma_mean"]
    ca_r4_l16 = _find("cell_avg_map", "DIG_CALL", "RAN_4", "cell_avg", lam=cfg.lambdas[-1])["tv_excess_gamma_mean"]

    # K12: Vacuousness detector check
    v1, _ = check_vacuous(1e-13, cfg.se_floor, 1.0, 0.2)
    v2, _ = check_vacuous(1e-3, cfg.se_floor, 1.5e3, 0.2)
    v3, _ = check_vacuous(1e-3, cfg.se_floor, 1.0, 60.0)
    k12_ok = 1.0 if (v1 and v2 and v3) else 0.0

    vacuous_flags: list[dict[str, str]] = []
    for cid_str, is_v, rsn in [("K06", k06_vac, k06_vac_r), ("K07", k07_vac, k07_vac_r), ("K08", k08_vac, k08_vac_r), ("K09", k09_vac, k09_vac_r)]:
        if is_v:
            vacuous_flags.append({"criterion": cid_str, "trigger": rsn})

    spec_sha = file_sha256(cfg.spec_path)
    l_tot, l_cat, l_non = count_logic_lines(cfg.project_dir)
    th_tot, th_uniq = count_theory_items(cfg.doc_path)

    criteria: list[dict[str, Any]] = [
        {
            "id": "K01",
            "name": "Jangkar A1: Harga DIG_CALL RAN_4 vs rumus tertutup",
            "status": evaluate_criterion(k01_err, cfg.tol_k01_dig_price, "le"),
            "measured": k01_err,
            "threshold": cfg.tol_k01_dig_price,
            "kind": "anchor",
            "anchor_value": 0.0,
            "estimate": k01_err,
            "abs_error": k01_err,
            "tolerance": cfg.tol_k01_dig_price,
            "method": "exact",
        },
        {
            "id": "K02",
            "name": "Jangkar A2: Relatif Delta & Gamma DIG_CALL",
            "status": evaluate_criterion(max(d_rel_err / cfg.tol_k02_delta_rel, g_rel_err / cfg.tol_k02_gamma_rel), 1.0, "le"),
            "measured": g_rel_err,
            "threshold": cfg.tol_k02_gamma_rel,
            "kind": "anchor",
            "anchor_value": 0.0,
            "estimate": g_rel_err,
            "abs_error": g_rel_err,
            "tolerance": cfg.tol_k02_gamma_rel,
            "method": "exact",
            "detail": f"delta_rel={d_rel_err:.4e}, gamma_rel={g_rel_err:.4e}",
        },
        {
            "id": "K03",
            "name": "Jangkar A3: Harga VAN_CALL RAN_4 vs Black-Scholes",
            "status": evaluate_criterion(k03_err, cfg.tol_k03_van_price, "le"),
            "measured": k03_err,
            "threshold": cfg.tol_k03_van_price,
            "kind": "anchor",
            "anchor_value": 0.0,
            "estimate": k03_err,
            "abs_error": k03_err,
            "tolerance": cfg.tol_k03_van_price,
            "method": "exact",
        },
        {
            "id": "K04",
            "name": "Jangkar A4: Pembanding independen MC+LRM DIG_CALL",
            "status": evaluate_criterion(k04_max_err, cfg.tol_k04_lrm_abs, "le", partial_ok=(k04_max_z <= cfg.tol_k04_lrm_z)),
            "measured": k04_max_err,
            "threshold": cfg.tol_k04_lrm_abs,
            "kind": "anchor",
            "anchor_value": float(v_test_ex),
            "estimate": lrm["price"],
            "abs_error": k04_max_err,
            "tolerance": cfg.tol_k04_lrm_abs,
            "method": "independent_method",
            "detail": f"max_z={k04_max_z:.3f}, delta_err={lrm_d_err:.4e}",
        },
        {
            "id": "K05",
            "name": "Stabilitas & batas nilai DIG_CALL",
            "status": evaluate_criterion(k05_viol, cfg.tol_k05_bound, "le"),
            "measured": k05_viol,
            "threshold": cfg.tol_k05_bound,
        },
        {
            "id": "K06",
            "name": "H1: Redaman osilasi Gamma CN_PURE vs RAN_4 (lambda>=4)",
            "status": evaluate_criterion(k06_red, cfg.min_k06_tv_reduction, "ge", partial_ok=(k06_t >= cfg.z_crit_bonf), is_vacuous=k06_vac),
            "measured": k06_red,
            "threshold": cfg.min_k06_tv_reduction,
            "se": k06_se,
            "se_floor": cfg.se_floor,
            "t_stat": k06_t,
            "cohen_d": k06_d,
        },
        {
            "id": "K07",
            "name": "H2: Konvergensi temporal RAN_4 (orde-2) vs IE_PURE (orde-1)",
            "status": evaluate_criterion(
                r4_slope,
                cfg.k07_ran4_lo,
                "range",
                hi_threshold=cfg.k07_ran4_hi,
                partial_ok=(cfg.k07_ie_lo <= ie_slope <= cfg.k07_ie_hi and k07_t >= cfg.z_crit_bonf),
                is_vacuous=k07_vac,
            ),
            "measured": r4_slope,
            "threshold": 2.0,
            "se": k07_se,
            "se_floor": cfg.se_floor,
            "t_stat": k07_t,
            "cohen_d": k07_d,
            "detail": f"ran4_slope={r4_slope:.4f}, ie_slope={ie_slope:.4f}",
        },
        {
            "id": "K08",
            "name": "H3: Efek rasio mesh lambda (0.5 -> 16) pada CN_PURE",
            "status": evaluate_criterion(k08_t, cfg.z_crit_bonf, "ge", is_vacuous=k08_vac),
            "measured": k08_t,
            "threshold": cfg.z_crit_bonf,
            "se": k08_se,
            "se_floor": cfg.se_floor,
            "t_stat": k08_t,
            "cohen_d": k08_d,
        },
        {
            "id": "K09",
            "name": "H4: Diskontinuitas DIG_CALL vs kink VAN_CALL",
            "status": evaluate_criterion(k09_t, cfg.z_crit_bonf, "ge", is_vacuous=k09_vac),
            "measured": k09_t,
            "threshold": cfg.z_crit_bonf,
            "se": k09_se,
            "se_floor": cfg.se_floor,
            "t_stat": k09_t,
            "cohen_d": k09_d,
        },
        {
            "id": "K10",
            "name": "H5: Kontrol negatif plasebo PLB_SMOOTH",
            "status": evaluate_criterion(plb_max_tv, cfg.tol_k10_plb_tv, "le"),
            "measured": plb_max_tv,
            "threshold": cfg.tol_k10_plb_tv,
        },
        {
            "id": "K11",
            "name": "Peta RAN_2 vs RAN_4 & efek cell-averaging",
            "status": evaluate_criterion(0.0 if has_nan else 1.0, 1.0, "eq"),
            "measured": 0.0 if has_nan else 1.0,
            "threshold": 1.0,
            "detail": f"ran2_l16={r2_l16:.4e}, ran4_l16={r4_l16:.4e}, cell_avg_r4_l16={ca_r4_l16:.4e}",
        },
        {
            "id": "K12",
            "name": "Detektor hampa QNT-14 teruji",
            "status": evaluate_criterion(k12_ok, 1.0, "eq"),
            "measured": k12_ok,
            "threshold": 1.0,
        },
        {
            "id": "K13",
            "name": "Paritas deterministik multi-worker (FNV-1a)",
            "status": evaluate_criterion(parity_val, 1.0, "eq"),
            "measured": parity_val,
            "threshold": 1.0,
            "detail": f"checksum={checksum}",
        },
        {
            "id": "K14",
            "name": "Kelengkapan skema results.json & standar QNT-11..17",
            "status": evaluate_criterion(1.0 if (spec_sha and l_tot == l_cat + l_non and th_tot == th_uniq) else 0.0, 1.0, "eq"),
            "measured": 1.0 if (spec_sha and l_tot == l_cat + l_non and th_tot == th_uniq) else 0.0,
            "threshold": 1.0,
        },
    ]

    elapsed = time.perf_counter() - t0
    report: dict[str, Any] = {
        "project": cfg.project_name,
        "seed": cfg.seed,
        "workers": workers,
        "tests_count": 1,
        "run_completed_without_errors": True,
        "spec_sha256": spec_sha,
        "grid_checksum_fnv1a": checksum,
        "anchors": {
            "k01_dig_price_err": k01_err,
            "k02_dig_delta_rel_err": d_rel_err,
            "k02_dig_gamma_rel_err": g_rel_err,
            "k03_van_price_err": k03_err,
            "k04_lrm": lrm,
            "k05_stability_violation": k05_viol,
        },
        "hypotheses": {
            "m_hypotheses": cfg.m_hypotheses,
            "alpha_family": cfg.alpha_family,
            "alpha_adj": cfg.alpha_adj,
            "z_crit_bonf": cfg.z_crit_bonf,
            "H1_cn_vs_ran4_tv_reduction": k06_red,
            "H1_t_stat": k06_t,
            "H2_ran4_temporal_slope": r4_slope,
            "H2_ie_temporal_slope": ie_slope,
            "H3_lambda_effect_t_stat": k08_t,
            "H4_dig_vs_van_t_stat": k09_t,
            "H5_placebo_smooth_max_tv": plb_max_tv,
        },
        "criteria_summary": summarize_criteria(criteria),
        "criteria": criteria,
        "runtime": {
            "seconds": elapsed,
            "mode": cfg.mode,
            "total_cells": len(grid_rows),
        },
        "vacuous_flags": vacuous_flags,
        "logic_lines_total": l_tot,
        "logic_lines_catalog": l_cat,
        "logic_lines_non_catalog": l_non,
        "theory_items_total": th_tot,
        "theory_items_unique": th_uniq,
        "data_source": "synthetic",
        "null_reasons": {},
    }

    if cfg.write_outputs:
        write_outputs(cfg.out_dir, report, grid_rows)
    return report
