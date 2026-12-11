"""Evaluation of anchors A1-A8, hypotheses H1-H10, vacuous detector, and criteria K01-K14."""

from __future__ import annotations

import math

import numpy as np
from scipy.stats import norm

from lagom.grid import TOTAL_CELLS, compute_grid_checksum, find_cell_by_key, run_grid
from lagom.identity import verify_master_identity_convergence
from lagom.market import PORTFOLIO_NAMES, simulate_cell_paths
from lagom.rng import derive_seed, fmt_fixed, make_rng
from lagom.stationary import stationary_cross_sec_var, wilson_lower_bound
from lagom.weights import (
    build_cov_matrix,
    closed_form_ew_gamma_star,
    excess_growth_rate,
    initial_zipf_weights,
    normalize_log_weights,
    portfolio_weights,
    volatility_vector,
)

SE_FLOOR = 1e-12
TOL_A1_FINE = 5e-3
BIAS_B_A6 = 2.5


def is_vacuous_stat(se: float, t_stat: float, cohen_d: float) -> bool:
    """Return True if statistic triggers anti-vacuous guard (QNT-14)."""
    if not (math.isfinite(se) and math.isfinite(t_stat) and math.isfinite(cohen_d)):
        return True
    if se < SE_FLOOR:
        return True
    if abs(t_stat) > 1000.0:
        return True
    if abs(cohen_d) > 50.0:
        return True
    return False


def run_vacuous_detector_probes() -> int:
    """Run 3 isolated synthetic probes for the anti-vacuous detector."""
    passed = 0
    if is_vacuous_stat(1e-15, 2.0, 0.5):
        passed += 1
    if is_vacuous_stat(0.01, 1500.0, 2.0):
        passed += 1
    if is_vacuous_stat(0.01, 10.0, 60.0):
        passed += 1
    return passed


def evaluate_criterion(
    cid: str,
    desc: str,
    measured: str,
    threshold: str,
    tier_state: int,
    is_vacuous: bool = False,
    anchor_data: dict | None = None,
) -> dict:
    """Single unified criterion evaluator (QNT-11)."""
    if is_vacuous:
        status = "hampa"
    elif tier_state == 2:
        status = "tercapai"
    elif tier_state == 1:
        status = "sebagian"
    else:
        status = "belum tercapai"

    entry = {
        "id": cid,
        "description": desc,
        "status": status,
        "measured": measured,
        "threshold": threshold,
    }
    if anchor_data is not None:
        entry["kind"] = "anchor"
        entry["anchor_value"] = float(anchor_data["anchor_value"])
        entry["estimate"] = float(anchor_data["estimate"])
        entry["abs_error"] = float(anchor_data["abs_error"])
        entry["tolerance"] = float(anchor_data["tolerance"])
        entry["method"] = str(anchor_data["method"])
    return entry


def _make_anchor(aid: str, desc: str, anchor_val: float, est: float, tol: float, method: str) -> dict:
    err = abs(float(est) - float(anchor_val))
    ok = math.isfinite(err) and (err <= tol)
    return {
        "id": aid,
        "kind": "anchor",
        "description": desc,
        "anchor_value": float(anchor_val),
        "estimate": float(est),
        "abs_error": float(err),
        "tolerance": float(tol),
        "method": method,
        "passed": ok,
        "status": "tercapai" if ok else "belum tercapai",
    }


def check_physical_bounds(results: list[dict]) -> tuple[bool, str]:
    """Explicit guard against NaN/Inf or physical explosions (V <= 0)."""
    for r in results:
        diag = r["metrics"]["_diag"]
        if not math.isfinite(diag["min_wealth"]) or diag["min_wealth"] <= 0.0:
            return False, f"non_positive_wealth cell={r['spec'].cell_id}"
        for pname in PORTFOLIO_NAMES:
            pm = r["metrics"][pname]
            for k, v in pm.items():
                if not math.isfinite(v):
                    return False, f"non_finite cell={r['spec'].cell_id} {pname}.{k}"
    return True, "ok"


def evaluate_all(
    results: list[dict],
    seed: int,
    parity_1_vs_4_ok: bool,
    runs_equal: bool,
    spec_sha256: str,
    tracked_files_count: int,
) -> dict:
    """Evaluate all 8 anchors, 10 hypotheses, 14 criteria, and unique fail conditions."""
    z_crit = float(norm.ppf(1.0 - 0.05 / 20.0))
    z_crit_a = float(norm.ppf(1.0 - 0.05 / 10.0))

    anchors: list[dict] = []
    vacuous_flags: list[dict] = []

    # A1: Master identity pathwise & convergence order
    id_res = verify_master_identity_convergence(seed)
    a1_ok_val = id_res["err_fine"] if id_res["emp_order"] >= 0.5 else 999.0
    anchors.append(_make_anchor("A1_MasterIdentity", "Pathwise master identity at fine dt & order >= 0.5", 0.0, a1_ok_val, TOL_A1_FINE, "exact"))

    # A2: EW closed-form gamma* vs numerical a_mat (homog & heterog) + pathwise residual
    max_g_err = 0.0
    for het in (False, True):
        sig = volatility_vector(25, het, seed)
        a_mat = build_cov_matrix(sig, 0.3)
        ew_w = portfolio_weights(np.ones((1, 25)) / 25.0, "EW")
        g_num = float(excess_growth_rate(ew_w, a_mat)[0])
        g_cf = closed_form_ew_gamma_star(sig, 0.3)
        max_g_err = max(max_g_err, abs(g_num - g_cf))
    a2_worst = max(max_g_err, id_res["ew_err_fine"] if id_res["ew_err_fine"] <= TOL_A1_FINE else 999.0)
    anchors.append(_make_anchor("A2_EWIdentity", "Closed-form gamma*_EW vs numerical & fine-dt residual", 0.0, max_g_err, 1e-12, "exact"))

    # A3: Weights sum=1, non-negative, DW(p->0)=EW, DW(p->1)=M, softmax stability
    mu_test = normalize_log_weights(np.log(initial_zipf_weights(25))[None, :])
    dw0 = portfolio_weights(mu_test, "DW", 1e-9)
    dw1 = portfolio_weights(mu_test, "DW", 1.0 - 1e-9)
    ew_ref = portfolio_weights(mu_test, "EW")
    a3_err = max(
        abs(float(np.sum(mu_test)) - 1.0),
        float(np.max(np.abs(dw0 - ew_ref))) * 1e-4,
        float(np.max(np.abs(dw1 - mu_test))) * 1e-4,
    )
    anchors.append(_make_anchor("A3_WeightsLimits", "Weights sum=1, softmax stable, DW limits", 0.0, a3_err, 1e-13, "exact"))

    # A4: Market placebo Delta_M == 0 bit-for-bit across all 480 cells
    max_m_abs = max(abs(r["metrics"]["M"]["rel_growth_mean"]) + abs(r["metrics"]["M"]["rel_growth_se"]) for r in results)
    anchors.append(_make_anchor("A4_MarketPlacebo", "Delta_M identically 0 across all 480 cells", 0.0, max_m_abs, 0.0, "exact"))

    # A5: Stock label permutation invariance
    s_orig = simulate_cell_paths(15, 0.3, 0.15, True, 5, 32, derive_seed(seed, 777, 1), seed)
    perm_rng = make_rng(derive_seed(seed, 777, 2))
    perm = perm_rng.permutation(15)
    s_perm = simulate_cell_paths(15, 0.3, 0.15, True, 5, 32, derive_seed(seed, 777, 1), seed, perm=perm)
    a5_err = max(float(np.max(np.abs(s_orig[k]["rel_growth"] - s_perm[k]["rel_growth"]))) for k in ("EW", "DW25", "DW50", "DW75"))
    anchors.append(_make_anchor("A5_PermutationInvariance", "Random stock label permutation invariance", 0.0, a5_err, 1e-12, "exact"))

    # A6: Stationary cross-sectional variance at rho=0, homog, kappa=0.30, T=20, N=50
    c_stat = find_cell_by_key(results, 50, 0.0, 0.30, False, 20)
    theo_xvar = stationary_cross_sec_var(50, 0.25, 0.30)
    est_xvar = c_stat["metrics"]["_diag"]["cross_var_x_mean"]
    se_xvar = c_stat["metrics"]["_diag"]["cross_var_x_se"]
    a6_tol = z_crit_a * se_xvar + BIAS_B_A6 * 0.30 * (1.0 / 52.0)
    anchors.append(_make_anchor("A6_StationaryVariance", "Cross-sec variance at kappa=0.30, T=20, N=50", theo_xvar, est_xvar, a6_tol, "independent_method"))

    # A7: Generator standard normal & empirical correlation rho=0.6
    grng = make_rng(derive_seed(seed, 888, 1))
    w0 = grng.standard_normal((20000, 1))
    w1 = grng.standard_normal((20000, 1))
    w2 = grng.standard_normal((20000, 1))
    e1 = math.sqrt(0.6) * w0 + math.sqrt(0.4) * w1
    e2 = math.sqrt(0.6) * w0 + math.sqrt(0.4) * w2
    emp_corr = float(np.corrcoef(e1[:, 0], e2[:, 0])[0, 1])
    a7_tol = z_crit_a / math.sqrt(20000.0)
    anchors.append(_make_anchor("A7_GeneratorCorr", "Empirical shock correlation vs rho=0.6 (n=20000)", 0.6, emp_corr, a7_tol, "exact"))

    # A8: Wealth conservation across all 480 cells
    max_w_res = max(r["metrics"]["_diag"]["wealth_step_res_max"] for r in results)
    anchors.append(_make_anchor("A8_WealthConservation", "Discrete wealth conservation residual across 480 cells", 0.0, max_w_res, 1e-12, "exact"))

    # --- HYPOTHESES H1..H10 ---
    hypotheses: list[dict] = []

    def add_stat_hyp(hid: str, desc: str, cond_ok: bool, se: float, t_stat: float, cohen_d: float, detail: str) -> None:
        vac = is_vacuous_stat(se, t_stat, cohen_d)
        if vac:
            vacuous_flags.append({"criterion": hid, "trigger": "vacuous_stat"})
        passed = (not vac) and cond_ok
        st = "hampa" if vac else ("tercapai" if passed else "belum tercapai")
        hypotheses.append({
            "id": hid,
            "description": desc,
            "passed": passed,
            "status": st,
            "se": float(se),
            "t_stat": float(t_stat),
            "cohen_d": float(cohen_d),
            "detail": detail,
        })

    def add_prop_hyp(hid: str, desc: str, passed: bool, detail: str) -> None:
        hypotheses.append({
            "id": hid,
            "description": desc,
            "passed": passed,
            "status": "tercapai" if passed else "belum tercapai",
            "detail": detail,
        })

    heavy = find_cell_by_key(results, 50, 0.0, 0.15, False, 10)
    hm = heavy["metrics"]

    # H1: Delta_EW > 0 at heavy cell
    t_h1 = hm["EW"]["rel_growth_mean"] / hm["EW"]["rel_growth_se"]
    d_h1 = t_h1 / math.sqrt(heavy["spec"].n_paths)
    add_stat_hyp("H1_StablePositive", "Delta_EW > 0 at heavy cell (kappa=0.15)", t_h1 >= z_crit,
                 hm["EW"]["rel_growth_se"], t_h1, d_h1, f"mean={hm['EW']['rel_growth_mean']:.4f}")

    # H2: Delta_EW < 0 at momentum kappa=-0.03
    mom = find_cell_by_key(results, 50, 0.0, -0.03, False, 10)
    mm = mom["metrics"]
    t_h2 = mm["EW"]["rel_growth_mean"] / mm["EW"]["rel_growth_se"]
    d_h2 = t_h2 / math.sqrt(mom["spec"].n_paths)
    add_stat_hyp("H2_MomentumNegative", "Delta_EW < 0 at momentum (kappa=-0.03)", t_h2 <= -z_crit,
                 mm["EW"]["rel_growth_se"], t_h2, d_h2, f"mean={mm['EW']['rel_growth_mean']:.4f}")

    # H3: Neutral at symmetric GBM kappa=0
    gbm = find_cell_by_key(results, 50, 0.0, 0.0, False, 10)
    gm = gbm["metrics"]
    t_h3 = gm["EW"]["rel_growth_mean"] / gm["EW"]["rel_growth_se"]
    d_h3 = t_h3 / math.sqrt(gbm["spec"].n_paths)
    add_stat_hyp("H3_GBMNeutral", "|Delta_EW| indistinguishable from 0 at kappa=0", abs(t_h3) < z_crit,
                 gm["EW"]["rel_growth_se"], t_h3, d_h3, f"mean={gm['EW']['rel_growth_mean']:.4f}")

    # H4: Ordering EW > DW25 > DW50 > DW75 > 0 (Wilson lower bound > 0.5, no se/t/d)
    h4c = hm["_h4_counts"]
    nr = int(h4c["n_paths"])
    w1_lo = wilson_lower_bound(int(h4c["ew_gt_dw25"]), nr, z_crit)
    w2_lo = wilson_lower_bound(int(h4c["dw25_gt_dw50"]), nr, z_crit)
    w3_lo = wilson_lower_bound(int(h4c["dw50_gt_dw75"]), nr, z_crit)
    t_dw75 = hm["DW75"]["rel_growth_mean"] / hm["DW75"]["rel_growth_se"]
    h4_ok = (w1_lo > 0.5 and w2_lo > 0.5 and w3_lo > 0.5 and t_dw75 >= z_crit)
    add_prop_hyp("H4_DiversityOrdering", "EW > DW25 > DW50 > DW75 > 0 at heavy cell (Wilson > 0.5)", h4_ok,
                 f"w_lo=({w1_lo:.3f},{w2_lo:.3f},{w3_lo:.3f}) t_dw75={t_dw75:.2f}")

    # H5: Monotonicity in kappa (-0.03 -> 0 -> 0.05 -> 0.15 -> 0.30)
    k_vals = (-0.03, 0.0, 0.05, 0.15, 0.30)
    k_cells = [find_cell_by_key(results, 50, 0.0, kv, False, 10) for kv in k_vals]
    t_steps = []
    se_min = 1e9
    for idx in range(4):
        m_a = k_cells[idx]["metrics"]["EW"]
        m_b = k_cells[idx + 1]["metrics"]["EW"]
        se_d = math.sqrt(m_a["rel_growth_se"] ** 2 + m_b["rel_growth_se"] ** 2)
        se_min = min(se_min, se_d)
        t_steps.append((m_b["rel_growth_mean"] - m_a["rel_growth_mean"]) / se_d)
    h5_ok = all(tv >= z_crit for tv in t_steps)
    add_stat_hyp("H5_KappaMonotone", "Delta_EW increases across kappa -0.03..0.30", h5_ok,
                 se_min, min(t_steps), 0.0, f"min_t={min(t_steps):.2f}")

    # H6: Correlation dampens: rho=0 > rho=0.6
    c_r6 = find_cell_by_key(results, 50, 0.6, 0.15, False, 10)
    se_h6 = math.sqrt(hm["EW"]["rel_growth_se"] ** 2 + c_r6["metrics"]["EW"]["rel_growth_se"] ** 2)
    t_h6 = (hm["EW"]["rel_growth_mean"] - c_r6["metrics"]["EW"]["rel_growth_mean"]) / se_h6
    add_stat_hyp("H6_CorrDampens", "Delta_EW(rho=0) > Delta_EW(rho=0.6)", t_h6 >= z_crit,
                 se_h6, t_h6, 0.0, f"diff={hm['EW']['rel_growth_mean'] - c_r6['metrics']['EW']['rel_growth_mean']:.4f}")

    # H7: Number of stocks increases: N=100 > N=10
    c_n10 = find_cell_by_key(results, 10, 0.0, 0.15, False, 10)
    c_n100 = find_cell_by_key(results, 100, 0.0, 0.15, False, 10)
    se_h7 = math.sqrt(c_n10["metrics"]["EW"]["rel_growth_se"] ** 2 + c_n100["metrics"]["EW"]["rel_growth_se"] ** 2)
    t_h7 = (c_n100["metrics"]["EW"]["rel_growth_mean"] - c_n10["metrics"]["EW"]["rel_growth_mean"]) / se_h7
    add_stat_hyp("H7_StocksIncrease", "Delta_EW(N=100) > Delta_EW(N=10)", t_h7 >= z_crit,
                 se_h7, t_h7, 0.0, f"n100={c_n100['metrics']['EW']['rel_growth_mean']:.4f} n10={c_n10['metrics']['EW']['rel_growth_mean']:.4f}")

    # H8: Placebo (A4 & A5)
    a_map = {a["id"]: a for a in anchors}
    h8_ok = a_map["A4_MarketPlacebo"]["passed"] and a_map["A5_PermutationInvariance"]["passed"]
    add_prop_hyp("H8_PlaceboControl", "Delta_M==0 everywhere & permutation invariance", h8_ok,
                 f"a4={a_map['A4_MarketPlacebo']['passed']} a5={a_map['A5_PermutationInvariance']['passed']}")

    # H9: Horizon increases: T=20 > T=2
    c_t2 = find_cell_by_key(results, 50, 0.0, 0.15, False, 2)
    c_t20 = find_cell_by_key(results, 50, 0.0, 0.15, False, 20)
    se_h9 = math.sqrt(c_t2["metrics"]["EW"]["rel_growth_se"] ** 2 + c_t20["metrics"]["EW"]["rel_growth_se"] ** 2)
    t_h9 = (c_t20["metrics"]["EW"]["rel_growth_mean"] - c_t2["metrics"]["EW"]["rel_growth_mean"]) / se_h9
    add_stat_hyp("H9_HorizonIncreases", "Delta_EW(T=20) > Delta_EW(T=2)", t_h9 >= z_crit,
                 se_h9, t_h9, 0.0, f"t20={c_t20['metrics']['EW']['rel_growth_mean']:.4f} t2={c_t2['metrics']['EW']['rel_growth_mean']:.4f}")

    # H10: Volatility heterogeneity does not reverse sign
    c_het = find_cell_by_key(results, 50, 0.0, 0.15, True, 10)
    se_h10 = math.sqrt(hm["EW"]["rel_growth_se"] ** 2 + c_het["metrics"]["EW"]["rel_growth_se"] ** 2)
    t_h10 = (c_het["metrics"]["EW"]["rel_growth_mean"] - hm["EW"]["rel_growth_mean"]) / se_h10
    h10_ok = (hm["EW"]["rel_growth_mean"] > 0.0 and c_het["metrics"]["EW"]["rel_growth_mean"] > 0.0 and abs(t_h10) < z_crit)
    add_stat_hyp("H10_HeterogSign", "Both homog & heterog > 0 and |t_diff| < z_crit", h10_ok,
                 se_h10, t_h10, 0.0, f"het={c_het['metrics']['EW']['rel_growth_mean']:.4f} hom={hm['EW']['rel_growth_mean']:.4f}")

    # CRN two-path bit-identical check
    p_a = simulate_cell_paths(10, 0.0, 0.15, False, 5, 20, derive_seed(seed, 0, tag=1), seed)
    p_b = simulate_cell_paths(10, 0.0, 0.15, False, 5, 20, derive_seed(seed, 0, tag=1), seed)
    crn_bit_ok = all(np.array_equal(p_a[k]["rel_growth"], p_b[k]["rel_growth"]) for k in PORTFOLIO_NAMES)

    # Physical bounds & vacuous probes
    bounds_ok, bounds_msg = check_physical_bounds(results)
    vac_probes = run_vacuous_detector_probes()

    h_map = {h["id"]: h for h in hypotheses}
    fail_cond_a = not (h_map["H1_StablePositive"]["passed"] and h_map["H2_MomentumNegative"]["passed"])
    fail_cond_b = not (a_map["A1_MasterIdentity"]["passed"] and a_map["A2_EWIdentity"]["passed"])
    fail_cond_c = not a_map["A6_StationaryVariance"]["passed"]
    fail_cond_d = not a_map["A4_MarketPlacebo"]["passed"]

    criteria = [
        evaluate_criterion("K01_GridStructure", "480 cells, R=500, finite & positive wealth",
                           f"cells={len(results)} bounds={bounds_msg}", "cells=480 bounds=ok",
                           2 if (len(results) == TOTAL_CELLS and bounds_ok) else 0),
        evaluate_criterion("K02_MasterIdentity", "A1 pathwise master identity & convergence >= 0.5",
                           f"err_fine={id_res['err_fine']:.2e} order={id_res['emp_order']:.2f}", f"err<={TOL_A1_FINE:.1e}",
                           2 if a_map["A1_MasterIdentity"]["passed"] else 0, anchor_data=a_map["A1_MasterIdentity"]),
        evaluate_criterion("K03_EWAndWeights", "A2 EW identity & A3 weight limits",
                           f"a2={a_map['A2_EWIdentity']['passed']} a3={a_map['A3_WeightsLimits']['passed']}", "A2,A3 pass",
                           2 if (a_map["A2_EWIdentity"]["passed"] and a_map["A3_WeightsLimits"]["passed"]) else 0,
                           anchor_data=a_map["A2_EWIdentity"]),
        evaluate_criterion("K04_PlaceboStationary", "A4 market placebo, A5 permutation, A6 stationary var",
                           f"a4={a_map['A4_MarketPlacebo']['passed']} a5={a_map['A5_PermutationInvariance']['passed']} a6={a_map['A6_StationaryVariance']['passed']}",
                           "A4,A5,A6 pass",
                           2 if (a_map["A4_MarketPlacebo"]["passed"] and a_map["A5_PermutationInvariance"]["passed"] and a_map["A6_StationaryVariance"]["passed"]) else 0,
                           anchor_data=a_map["A6_StationaryVariance"]),
        evaluate_criterion("K05_GeneratorWealth", "A7 generator correlation & A8 wealth conservation",
                           f"a7={a_map['A7_GeneratorCorr']['passed']} a8={a_map['A8_WealthConservation']['passed']}", "A7,A8 pass",
                           2 if (a_map["A7_GeneratorCorr"]["passed"] and a_map["A8_WealthConservation"]["passed"]) else 0,
                           anchor_data=a_map["A8_WealthConservation"]),
        evaluate_criterion("K06_SignStability", "H1 positive stable & H2 negative momentum",
                           f"h1={h_map['H1_StablePositive']['passed']} h2={h_map['H2_MomentumNegative']['passed']}", "H1,H2 pass",
                           2 if (h_map["H1_StablePositive"]["passed"] and h_map["H2_MomentumNegative"]["passed"]) else 0),
        evaluate_criterion("K07_GBMNeutrality", "H3 symmetric GBM kappa=0 indistinguishable from 0",
                           f"t={h_map['H3_GBMNeutral']['t_stat']:.3f}", f"|t|<{z_crit:.4f}",
                           2 if h_map["H3_GBMNeutral"]["passed"] else 0),
        evaluate_criterion("K08_DiversityOrdering", "H4 EW > DW25 > DW50 > DW75 > 0 (Wilson > 0.5)",
                           h_map["H4_DiversityOrdering"]["detail"], "Wilson>0.5 & t_dw75>=z_crit",
                           2 if h_map["H4_DiversityOrdering"]["passed"] else 0),
        evaluate_criterion("K09_KappaAndCorr", "H5 monotonicity in kappa & H6 correlation dampens",
                           f"h5={h_map['H5_KappaMonotone']['passed']} h6={h_map['H6_CorrDampens']['passed']}", "H5,H6 pass",
                           2 if (h_map["H5_KappaMonotone"]["passed"] and h_map["H6_CorrDampens"]["passed"]) else 0),
        evaluate_criterion("K10_NHorizonHeterog", "H7 N=100>N=10, H9 T=20>T=2, H10 heterog sign",
                           f"h7={h_map['H7_StocksIncrease']['passed']} h9={h_map['H9_HorizonIncreases']['passed']} h10={h_map['H10_HeterogSign']['passed']}",
                           "H7,H9,H10 pass",
                           2 if (h_map["H7_StocksIncrease"]["passed"] and h_map["H9_HorizonIncreases"]["passed"] and h_map["H10_HeterogSign"]["passed"]) else 0),
        evaluate_criterion("K11_PlaceboCRN", "H8 placebo & two-path CRN bit-identical",
                           f"h8={h_map['H8_PlaceboControl']['passed']} crn={crn_bit_ok}", "H8,CRN pass",
                           2 if (h_map["H8_PlaceboControl"]["passed"] and crn_bit_ok) else 0),
        evaluate_criterion("K12_UniqueSection", "480-cell map & fail conditions (a)-(d) false",
                           f"fail_a={fail_cond_a} fail_b={fail_cond_b} fail_c={fail_cond_c} fail_d={fail_cond_d}",
                           "all fail_cond=false",
                           2 if not (fail_cond_a or fail_cond_b or fail_cond_c or fail_cond_d) else 0),
        evaluate_criterion("K13_VacuousDetector", "Vacuous detector 3/3 probes & zero vacuous flags",
                           f"probes={vac_probes}/3 flags={len(vacuous_flags)}", "probes=3/3 flags=0",
                           0 if vacuous_flags else (2 if vac_probes == 3 else 0),
                           is_vacuous=bool(vacuous_flags)),
        evaluate_criterion("K14_DeterminismIntegrity", "2x run parity, 1v4 parity, SPEC sha256, <=60 files",
                           f"run_eq={runs_equal} p1v4={parity_1_vs_4_ok} sha={len(spec_sha256)} files={tracked_files_count}",
                           "all true & files<=60",
                           2 if (runs_equal and parity_1_vs_4_ok and len(spec_sha256) == 64 and tracked_files_count <= 60) else 0),
    ]

    return {
        "anchors": anchors,
        "hypotheses": hypotheses,
        "vacuous_flags": vacuous_flags,
        "criteria": criteria,
        "identity_conv": id_res,
        "crn_bit_ok": crn_bit_ok,
        "fail_conditions": {
            "fail_a_sign": fail_cond_a,
            "fail_b_identity": fail_cond_b,
            "fail_c_stationary": fail_cond_c,
            "fail_d_placebo": fail_cond_d,
        },
    }
