"""Data-driven evaluation of A1-A5, H1-H4, QNT-06 convergence map, QNT-14 vacuous guard, and K01-K10."""

from __future__ import annotations

import math
from typing import Any
import numpy as np

from .grid import CellResult, N_GRID, SIGMA0_GRID, SIGMA_U_GRID
from .metrics import compute_bonferroni_z_crit, fit_lambda_convergence_exponent

SE_FLOOR = 1e-12
T_STAT_VACUOUS_LIMIT = 1e3
COHEN_D_VACUOUS_LIMIT = 50.0


def evaluate_criterion(
    passed: bool,
    partial: bool,
    is_stochastic: bool,
    se: float | None,
    se_floor: float,
    t_stat: float | None,
    cohen_d: float | None,
    criterion_id: str,
    vacuous_flags: list[dict[str, str]],
) -> str:
    """Map measured criterion outcome and stochastic anti-vacuous checks to QNT-11/14 status."""
    if is_stochastic:
        if se is None or not math.isfinite(se) or se < se_floor:
            vacuous_flags.append({"criterion": criterion_id, "trigger": "se_below_floor"})
            return "hampa"
        if t_stat is not None and (not math.isfinite(t_stat) or abs(t_stat) > T_STAT_VACUOUS_LIMIT):
            vacuous_flags.append({"criterion": criterion_id, "trigger": "t_stat_exceeds_1e3"})
            return "hampa"
        if cohen_d is not None and (not math.isfinite(cohen_d) or abs(cohen_d) > COHEN_D_VACUOUS_LIMIT):
            vacuous_flags.append({"criterion": criterion_id, "trigger": "cohen_d_exceeds_50"})
            return "hampa"
    if passed:
        return "tercapai"
    if partial:
        return "sebagian"
    return "belum tercapai"


def _fmt_sci(val: float) -> float:
    return float(f"{val:.12e}")


def evaluate_all(
    cells: list[CellResult],
    parity_1_vs_4_ok: bool,
    vacuous_detector_ok: bool,
    spec_sha256: str,
    tracked_files_count: int,
    test_count: int,
    grid_gz_ok: bool,
) -> dict[str, Any]:
    """Evaluate all 5 anchors, 4 hypotheses, QNT-06 rate map, and 10 criteria from measured data."""
    nontrivial = [c for c in cells if not c.placebo]
    placebos = [c for c in cells if c.placebo]
    vacuous_flags: list[dict[str, str]] = []

    z_crit = compute_bonferroni_z_crit(m_tests=10, alpha=0.05)

    # Check finite values across all cells
    non_finite_count = 0
    for c in cells:
        vals = (
            c.lambda_inf, c.lambda_first, c.lambda_last, c.max_rel_lambda_err,
            c.last_rel_lambda_err, c.beta_first, c.sigma_n, c.sigma_n_norm,
            c.soc_min, c.theory_profit, c.mc_insider_profit, c.mc_insider_se,
            c.mc_mm_profit, c.mc_mm_se, c.mc_noise_loss, c.mc_noise_se,
            c.mc_var_p_final, c.mc_var_p_se, c.mc_var_residual,
        )
        if any(not math.isfinite(v) for v in vals):
            non_finite_count += 1

    # --- A1 (exact): N=1 closed vs recursion & independent (tol 1e-10) ---
    n1_cells = [c for c in nontrivial if c.n_auctions == 1]
    a1_max_err = max(
        max(c.closed_err or 0.0, c.indep_err or 0.0)
        for c in n1_cells
    )
    a1_tol = 1e-10
    a1_status = evaluate_criterion(a1_max_err <= a1_tol, False, False, None, SE_FLOOR, None, None, "A1_N1_Exact", vacuous_flags)

    # --- A2 (analytic, stochastic): N=1 MC profit & Var(p_1) vs closed-form within z_crit ---
    # Pool standardized t-stats across the 9 N=1 cells; record worst-case cell for exact anchor identity |est - anch| == abs_error
    worst_a2_t = -1.0
    worst_a2_cell = n1_cells[0]
    worst_a2_is_var = False
    for c in n1_cells:
        th_prof = 0.5 * c.sigma_u * math.sqrt(c.sigma0)
        th_varp = 0.5 * c.sigma0
        t_prof = abs(c.mc_insider_profit - th_prof) / max(c.mc_insider_se, 1e-30)
        t_varp = abs(c.mc_var_p_final - th_varp) / max(c.mc_var_p_se, 1e-30)
        if t_prof >= worst_a2_t:
            worst_a2_t = t_prof
            worst_a2_cell = c
            worst_a2_is_var = False
        if t_varp > worst_a2_t:
            worst_a2_t = t_varp
            worst_a2_cell = c
            worst_a2_is_var = True

    if worst_a2_is_var:
        a2_anch = 0.5 * worst_a2_cell.sigma0
        a2_est = worst_a2_cell.mc_var_p_final
        a2_se = worst_a2_cell.mc_var_p_se
    else:
        a2_anch = 0.5 * worst_a2_cell.sigma_u * math.sqrt(worst_a2_cell.sigma0)
        a2_est = worst_a2_cell.mc_insider_profit
        a2_se = worst_a2_cell.mc_insider_se
    a2_err = abs(a2_est - a2_anch)
    a2_tol = z_crit * a2_se
    a2_t = (a2_est - a2_anch) / max(a2_se, 1e-30)
    a2_d = a2_t / math.sqrt(worst_a2_cell.n_reps)
    a2_status = evaluate_criterion(a2_err <= a2_tol, False, True, a2_se, SE_FLOOR, a2_t, a2_d, "A2_N1_MC", vacuous_flags)

    # --- A3 (independent_method): N in {2, 4, 8} recursion vs independent (tol 1e-8) ---
    a3_cells = [c for c in nontrivial if c.n_auctions in (2, 4, 8)]
    a3_max_err = max(c.indep_err or 0.0 for c in a3_cells)
    a3_tol = 1e-8
    a3_status = evaluate_criterion(a3_max_err <= a3_tol, False, False, None, SE_FLOOR, None, None, "A3_Multi_Indep", vacuous_flags)

    # --- A4 (exact): scale invariance across all (sigma0, sigma_u) pairs for each N (tol 1e-10) ---
    a4_max_err = 0.0
    for n_val in sorted({c.n_auctions for c in nontrivial}):
        group = [c for c in nontrivial if c.n_auctions == n_val]
        if len(group) < 2:
            continue
        norm_lams = [c.lambda_first * c.sigma_u / math.sqrt(c.sigma0) for c in group]
        norm_sigs = [c.sigma_n_norm for c in group]
        a4_max_err = max(
            a4_max_err,
            max(norm_lams) - min(norm_lams),
            max(norm_sigs) - min(norm_sigs),
        )
    a4_tol = 1e-10
    a4_status = evaluate_criterion(a4_max_err <= a4_tol, False, False, None, SE_FLOOR, None, None, "A4_ScaleInvariance", vacuous_flags)

    # --- A5 (analytic, stochastic): MM profit == 0 and noise_loss == insider_profit within z_crit ---
    worst_a5_t = -1.0
    worst_a5_est = 0.0
    worst_a5_anch = 0.0
    worst_a5_se = 1.0
    worst_a5_reps = 400
    for c in nontrivial:
        # Note: pathwise ins_p + mm_p == noise_loss => mm_p == noise_loss - ins_p
        t_mm = abs(c.mc_mm_profit - 0.0) / max(c.mc_mm_se, 1e-30)
        if t_mm > worst_a5_t:
            worst_a5_t = t_mm
            worst_a5_est = c.mc_mm_profit
            worst_a5_anch = 0.0
            worst_a5_se = c.mc_mm_se
            worst_a5_reps = c.n_reps
    a5_err = abs(worst_a5_est - worst_a5_anch)
    a5_tol = z_crit * worst_a5_se
    a5_t = (worst_a5_est - worst_a5_anch) / max(worst_a5_se, 1e-30)
    a5_d = a5_t / math.sqrt(worst_a5_reps)
    a5_status = evaluate_criterion(a5_err <= a5_tol, False, True, worst_a5_se, SE_FLOOR, a5_t, a5_d, "A5_MM_ZeroProfit", vacuous_flags)

    anchors = [
        {
            "id": "A1_N1_Exact",
            "kind": "anchor",
            "method": "exact",
            "anchor_value": 0.0,
            "estimate": _fmt_sci(a1_max_err),
            "abs_error": _fmt_sci(a1_max_err),
            "tolerance": a1_tol,
            "status": a1_status,
        },
        {
            "id": "A2_N1_MC",
            "kind": "anchor",
            "method": "analytic",
            "anchor_value": _fmt_sci(a2_anch),
            "estimate": _fmt_sci(a2_est),
            "abs_error": _fmt_sci(a2_err),
            "tolerance": _fmt_sci(a2_tol),
            "se": _fmt_sci(a2_se),
            "t_stat": round(a2_t, 6),
            "z_crit": round(z_crit, 6),
            "status": a2_status,
        },
        {
            "id": "A3_Multi_Indep",
            "kind": "anchor",
            "method": "independent_method",
            "anchor_value": 0.0,
            "estimate": _fmt_sci(a3_max_err),
            "abs_error": _fmt_sci(a3_max_err),
            "tolerance": a3_tol,
            "status": a3_status,
        },
        {
            "id": "A4_ScaleInvariance",
            "kind": "anchor",
            "method": "exact",
            "anchor_value": 0.0,
            "estimate": _fmt_sci(a4_max_err),
            "abs_error": _fmt_sci(a4_max_err),
            "tolerance": a4_tol,
            "status": a4_status,
        },
        {
            "id": "A5_MM_ZeroProfit",
            "kind": "anchor",
            "method": "analytic",
            "anchor_value": _fmt_sci(worst_a5_anch),
            "estimate": _fmt_sci(worst_a5_est),
            "abs_error": _fmt_sci(a5_err),
            "tolerance": _fmt_sci(a5_tol),
            "se": _fmt_sci(worst_a5_se),
            "t_stat": round(a5_t, 6),
            "z_crit": round(z_crit, 6),
            "status": a5_status,
        },
    ]

    # --- Unique Section (QNT-06): Convergence Rate p Map per (sigma0, sigma_u) ---
    rate_map: list[dict[str, Any]] = []
    for s0, su in sorted({(c.sigma0, c.sigma_u) for c in nontrivial}):
        combo = sorted(
            [c for c in nontrivial if c.sigma0 == s0 and c.sigma_u == su],
            key=lambda x: x.n_auctions,
        )
        ns = np.array([c.n_auctions for c in combo], dtype=np.float64)
        errs = np.array([c.last_rel_lambda_err for c in combo], dtype=np.float64)
        p_exp, c_coef, r2 = fit_lambda_convergence_exponent(ns, errs)
        rate_map.append(
            {
                "sigma0": s0,
                "sigma_u": su,
                "exponent_p": round(p_exp, 10),
                "prefactor_c": round(c_coef, 10),
                "r_squared": round(r2, 10),
            }
        )

    p_vals = [row["exponent_p"] for row in rate_map]
    p_spread = max(p_vals) - min(p_vals)
    p_min = min(p_vals)
    p_mean = sum(p_vals) / len(p_vals)

    # --- H1_LambdaConverges (deterministic over N grid) ---
    ref_combo = sorted(
        [c for c in nontrivial if c.sigma0 == 1.0 and c.sigma_u == 1.0],
        key=lambda x: x.n_auctions,
    )
    max_rel_seq = [c.max_rel_lambda_err for c in ref_combo]
    non_shrinking_steps = sum(1 for i in range(len(max_rel_seq) - 1) if max_rel_seq[i + 1] >= max_rel_seq[i])
    h1_pass = (non_shrinking_steps < 2) and (p_min > 0.0)
    h1_status = evaluate_criterion(h1_pass, False, False, None, SE_FLOOR, None, None, "H1_LambdaConverges", vacuous_flags)

    # --- H2_ProfitGrowsWithN (recursion monotone + MC N=32 vs N=1 contrast) ---
    th_prof_seq = [c.theory_profit for c in ref_combo]
    th_prof_drops = sum(1 for i in range(len(th_prof_seq) - 1) if th_prof_seq[i + 1] <= th_prof_seq[i])
    c_n1 = ref_combo[0]
    c_n32 = ref_combo[-1]
    h2_diff = c_n32.mc_insider_profit - c_n1.mc_insider_profit
    h2_se = math.sqrt(c_n32.mc_insider_se ** 2 + c_n1.mc_insider_se ** 2)
    h2_t = h2_diff / max(h2_se, 1e-30)
    h2_d = h2_t / math.sqrt(c_n32.n_reps)
    h2_pass = (th_prof_drops == 0) and (h2_t >= z_crit)
    h2_status = evaluate_criterion(h2_pass, th_prof_drops == 0 and h2_t > 0, True, h2_se, SE_FLOOR, h2_t, h2_d, "H2_ProfitGrowsWithN", vacuous_flags)

    # --- H3_InfoRevealedGrowsWithN (deterministic Sigma_N/Sigma_0 strictly decreasing & > 0) ---
    sig_norm_seq = [c.sigma_n_norm for c in ref_combo]
    sig_non_dec = sum(1 for i in range(len(sig_norm_seq) - 1) if sig_norm_seq[i + 1] >= sig_norm_seq[i])
    sig_neg = sum(1 for s in sig_norm_seq if s <= 0.0)
    h3_pass = (sig_non_dec == 0) and (sig_neg == 0)
    h3_status = evaluate_criterion(h3_pass, False, False, None, SE_FLOOR, None, None, "H3_InfoRevealedGrowsWithN", vacuous_flags)

    # --- H4_PlaceboNoEdge (stochastic negative control over all 90 placebo cells) ---
    worst_h4_t = -1.0
    worst_h4_cell = placebos[0]
    for c in placebos:
        t_val = abs(c.mc_insider_profit) / max(c.mc_insider_se, 1e-30)
        if t_val > worst_h4_t:
            worst_h4_t = t_val
            worst_h4_cell = c
    h4_t = worst_h4_cell.mc_insider_profit / max(worst_h4_cell.mc_insider_se, 1e-30)
    h4_d = h4_t / math.sqrt(worst_h4_cell.n_reps)
    h4_pass = abs(h4_t) <= z_crit
    h4_status = evaluate_criterion(
        h4_pass,
        False,
        True,
        worst_h4_cell.mc_insider_se,
        SE_FLOOR,
        h4_t,
        h4_d,
        "H4_PlaceboNoEdge",
        vacuous_flags,
    )

    hypotheses = [
        {
            "id": "H1_LambdaConverges",
            "status": h1_status,
            "passed": h1_status == "tercapai",
            "direction": "max_rel_lambda_err decreases as N increases",
            "start_n1_err": round(max_rel_seq[0], 6),
            "end_n32_err": round(max_rel_seq[-1], 6),
            "non_shrinking_steps": non_shrinking_steps,
            "exponent_p_mean": round(p_mean, 6),
        },
        {
            "id": "H2_ProfitGrowsWithN",
            "status": h2_status,
            "passed": h2_status == "tercapai",
            "direction": "expected insider profit increases with N (N=32 vs N=1)",
            "th_profit_n1": round(c_n1.theory_profit, 6),
            "th_profit_n32": round(c_n32.theory_profit, 6),
            "mc_diff_n32_minus_n1": round(h2_diff, 6),
            "se": _fmt_sci(h2_se),
            "t_stat": round(h2_t, 6),
            "cohen_d": round(h2_d, 6),
            "z_crit": round(z_crit, 6),
        },
        {
            "id": "H3_InfoRevealedGrowsWithN",
            "status": h3_status,
            "passed": h3_status == "tercapai",
            "direction": "Sigma_N / Sigma_0 decreases monotonically with N and stays > 0",
            "sigma_n_norm_n1": round(sig_norm_seq[0], 6),
            "sigma_n_norm_n32": round(sig_norm_seq[-1], 6),
            "non_decreasing_steps": sig_non_dec,
        },
        {
            "id": "H4_PlaceboNoEdge",
            "status": h4_status,
            "passed": h4_status == "tercapai",
            "direction": "placebo mean insider profit == 0 within z_crit",
            "worst_cell_id": worst_h4_cell.cell_id,
            "mean_profit": _fmt_sci(worst_h4_cell.mc_insider_profit),
            "se": _fmt_sci(worst_h4_cell.mc_insider_se),
            "t_stat": round(h4_t, 6),
            "cohen_d": round(h4_d, 6),
            "z_crit": round(z_crit, 6),
        },
    ]

    # --- QNT-06 unique section evaluation ---
    qnt06_fail_a = not h1_pass
    qnt06_fail_b = p_spread > 1e-8
    qnt06_fail_c = p_min <= 0.0
    qnt06_pass = not (qnt06_fail_a or qnt06_fail_b or qnt06_fail_c)
    k08_status = evaluate_criterion(qnt06_pass, False, False, None, SE_FLOOR, None, None, "K08_ConvergenceRateMap", vacuous_flags)

    # --- 10 Criteria K01..K10 ---
    k01_pass = len(nontrivial) == 90 and len(placebos) == 90 and all(c.n_reps == 400 for c in cells) and non_finite_count == 0 and grid_gz_ok
    k01_status = evaluate_criterion(k01_pass, False, False, None, SE_FLOOR, None, None, "K01_GridStructure", vacuous_flags)

    k02_pass = a1_status == "tercapai" and a2_status == "tercapai"
    k02_status = evaluate_criterion(k02_pass, a1_status == "tercapai" or a2_status == "tercapai", False, None, SE_FLOOR, None, None, "K02_AnchorsA1A2", vacuous_flags)

    k03_pass = a3_status == "tercapai"
    k03_status = evaluate_criterion(k03_pass, False, False, None, SE_FLOOR, None, None, "K03_AnchorA3Independent", vacuous_flags)

    k04_pass = a4_status == "tercapai" and a5_status == "tercapai"
    k04_status = evaluate_criterion(k04_pass, a4_status == "tercapai" or a5_status == "tercapai", False, None, SE_FLOOR, None, None, "K04_AnchorsA4A5", vacuous_flags)

    k05_status = evaluate_criterion(h1_status == "tercapai", False, False, None, SE_FLOOR, None, None, "K05_H1LambdaConverges", vacuous_flags)

    k06_pass = h2_status == "tercapai" and h3_status == "tercapai"
    k06_status = evaluate_criterion(k06_pass, h2_status == "tercapai" or h3_status == "tercapai", False, None, SE_FLOOR, None, None, "K06_H2H3ProfitAndInfo", vacuous_flags)

    k07_status = evaluate_criterion(h4_status == "tercapai", False, False, None, SE_FLOOR, None, None, "K07_H4PlaceboControl", vacuous_flags)

    k09_pass = vacuous_detector_ok and len(vacuous_flags) == 0
    k09_status = "hampa" if len(vacuous_flags) > 0 else evaluate_criterion(k09_pass, False, False, None, SE_FLOOR, None, None, "K09_AntiVacuousDetector", vacuous_flags)

    k10_pass = parity_1_vs_4_ok and len(spec_sha256) == 64 and tracked_files_count <= 40 and test_count == 1
    k10_status = evaluate_criterion(k10_pass, False, False, None, SE_FLOOR, None, None, "K10_DeterminismIntegrity", vacuous_flags)

    criteria = [
        {
            "id": "K01_GridStructure",
            "description": "90 nontrivial + 90 placebo cells, R=400, zero NaN/Inf, grid.csv.gz present",
            "status": k01_status,
            "measured": f"nontriv={len(nontrivial)} placebo={len(placebos)} R={cells[0].n_reps} non_finite={non_finite_count} gz={grid_gz_ok}",
            "threshold": "nontriv=90 placebo=90 R=400 non_finite=0 gz=true",
        },
        {
            "id": "K02_AnchorsA1A2",
            "description": "A1 N=1 closed vs recursion/indep (<=1e-10) and A2 MC N=1 within z_crit",
            "status": k02_status,
            "measured": f"a1_err={a1_max_err:.3e} a2_t={a2_t:.4f} z_crit={z_crit:.4f}",
            "threshold": "a1_err<=1e-10 and |a2_t|<=2.8070",
        },
        {
            "id": "K03_AnchorA3Independent",
            "description": "A3 N in {2,4,8} recursion vs independent solver (<=1e-8)",
            "status": k03_status,
            "kind": "anchor",
            "method": "independent_method",
            "anchor_value": 0.0,
            "estimate": _fmt_sci(a3_max_err),
            "abs_error": _fmt_sci(a3_max_err),
            "tolerance": a3_tol,
            "measured": f"a3_max_err={a3_max_err:.3e}",
            "threshold": "abs_error<=1e-8",
        },
        {
            "id": "K04_AnchorsA4A5",
            "description": "A4 scale invariance (<=1e-10) and A5 MM zero-profit / noise-loss balance within z_crit",
            "status": k04_status,
            "measured": f"a4_err={a4_max_err:.3e} a5_t={a5_t:.4f} z_crit={z_crit:.4f}",
            "threshold": "a4_err<=1e-10 and |a5_t|<=2.8070",
        },
        {
            "id": "K05_H1LambdaConverges",
            "description": "H1 max_n |lambda_n - lambda_inf|/lambda_inf shrinks monotonically with N",
            "status": k05_status,
            "measured": f"n1_err={max_rel_seq[0]:.4f} n32_err={max_rel_seq[-1]:.4f} non_shrink={non_shrinking_steps} p={p_mean:.4f}",
            "threshold": "non_shrink<2 and p>0",
        },
        {
            "id": "K06_H2H3ProfitAndInfo",
            "description": "H2 expected profit grows with N and H3 residual variance Sigma_N/Sigma_0 shrinks",
            "status": k06_status,
            "measured": f"prof_drops={th_prof_drops} h2_t={h2_t:.4f} sig_non_dec={sig_non_dec} sig32={sig_norm_seq[-1]:.4f}",
            "threshold": "prof_drops=0, h2_t>=2.8070, sig_non_dec=0",
        },
        {
            "id": "K07_H4PlaceboControl",
            "description": "H4 negative control placebo mean profit == 0 within z_crit and SE >= 1e-12",
            "status": k07_status,
            "measured": f"worst_t={h4_t:.4f} se={worst_h4_cell.mc_insider_se:.3e} z_crit={z_crit:.4f}",
            "threshold": "|t|<=2.8070 and se>=1e-12",
        },
        {
            "id": "K08_ConvergenceRateMap",
            "description": "QNT-06 unique section: log-log exponent p across 9 (Sigma0, sigma_u) pairs",
            "status": k08_status,
            "measured": f"p_mean={p_mean:.6f} p_spread={p_spread:.3e} min_r2={min(r['r_squared'] for r in rate_map):.6f}",
            "threshold": "H1 pass, p_spread<=1e-8, p>0",
        },
        {
            "id": "K09_AntiVacuousDetector",
            "description": "QNT-14 3-trigger vacuous detector self-probe live in run and vacuous_flags empty",
            "status": k09_status,
            "measured": f"detector_ok={vacuous_detector_ok} vacuous_flags={len(vacuous_flags)}",
            "threshold": "detector_ok=true vacuous_flags=0",
        },
        {
            "id": "K10_DeterminismIntegrity",
            "description": "Worker 1 vs 4 parity, locked SPEC SHA-256, 1 test, <=40 tracked files",
            "status": k10_status,
            "measured": f"parity_1v4={parity_1_vs_4_ok} spec_len={len(spec_sha256)} tests={test_count} files={tracked_files_count}",
            "threshold": "parity=true spec_len=64 tests=1 files<=40",
        },
    ]

    summary = {
        "total": len(criteria),
        "tercapai": sum(1 for c in criteria if c["status"] == "tercapai"),
        "sebagian": sum(1 for c in criteria if c["status"] == "sebagian"),
        "belum_tercapai": sum(1 for c in criteria if c["status"] == "belum tercapai"),
        "hampa": sum(1 for c in criteria if c["status"] == "hampa"),
        "belum_diketahui": sum(1 for c in criteria if c["status"] == "belum diketahui"),
    }

    return {
        "z_crit": round(z_crit, 12),
        "bonferroni_m": 10,
        "anchors": anchors,
        "hypotheses": hypotheses,
        "convergence_rate_map": rate_map,
        "criteria_summary": summary,
        "criteria": criteria,
        "vacuous_flags": vacuous_flags,
    }
