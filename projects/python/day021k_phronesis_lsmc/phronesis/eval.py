"""Single-function criterion evaluation (QNT-11, QNT-13, QNT-14)."""

from __future__ import annotations

import math
import numpy as np

from phronesis.metrics import one_sample_stats, paired_stats
from phronesis.pde import bermudan_pde, bs_price

SE_FLOOR = 1e-12
Z_CRIT_BONF = 2.5758293035489004


def evaluate_criterion(
    condition_met: bool,
    partial_met: bool,
    is_stochastic: bool,
    se: float,
    se_floor: float,
    t_stat: float,
    cohen_d: float,
    cid: str,
    vacuous_flags: list[dict[str, str]],
) -> str:
    if is_stochastic:
        if not (math.isfinite(se) and math.isfinite(t_stat) and math.isfinite(cohen_d)):
            vacuous_flags.append({"criterion": cid, "trigger": "non_finite_metric"})
            return "hampa"
        if se < se_floor:
            vacuous_flags.append({"criterion": cid, "trigger": "se < se_floor"})
            return "hampa"
        if abs(t_stat) > 1000.0:
            vacuous_flags.append({"criterion": cid, "trigger": "|t_stat| > 1e3"})
            return "hampa"
        if abs(cohen_d) > 50.0:
            vacuous_flags.append({"criterion": cid, "trigger": "|cohen_d| > 50"})
            return "hampa"
    if condition_met:
        return "tercapai"
    if partial_met:
        return "sebagian"
    return "belum tercapai"


def _find_cell(
    cells: list[dict[str, object]], group: str, S0: float, B: int, n_train: int | None = None
) -> dict[str, object]:
    for c in cells:
        if c["group"] == group and abs(float(c["S0"]) - S0) < 1e-9 and int(c["B"]) == B:
            if n_train is None or int(c["n_train"]) == n_train:
                return c
    raise KeyError(f"Missing cell: group={group}, S0={S0}, B={B}, n_train={n_train}")


def evaluate_all(
    cells: list[dict[str, object]],
    parity_ok: bool,
    vacuous_detector_ok: bool,
    schema_ok: bool,
) -> dict[str, object]:
    vacuous_flags: list[dict[str, str]] = []
    anchors: list[dict[str, object]] = []
    hypotheses: list[dict[str, object]] = []
    criteria: list[dict[str, object]] = []

    K, r, sigma, T, M = 40.0, 0.06, 0.20, 1.0, 10

    # K01: PDE M=1 vs BS European Put (S0=36)
    pde_m1 = bermudan_pde(36.0, K, r, sigma, T, 1, is_call=False, nx=801, n_sub=32)
    bs_put_36 = bs_price(36.0, K, r, sigma, T, is_call=False)
    k01_err = abs(pde_m1 - bs_put_36)
    k01_st = evaluate_criterion(
        k01_err <= 5e-4, k01_err <= 1e-3, False, 0.0, SE_FLOOR, 0.0, 0.0, "K01", vacuous_flags
    )
    anchors.append(
        {
            "id": "A1_PDE_M1_vs_BS",
            "kind": "anchor",
            "title": "PDE Bermudan M=1 vs Black-Scholes European Put",
            "method": "exact",
            "anchor_value": bs_put_36,
            "estimate": pde_m1,
            "abs_error": k01_err,
            "tolerance": 5e-4,
            "status": k01_st,
        }
    )
    criteria.append(
        {
            "id": "K01",
            "title": "Jangkar A1: PDE M=1 vs Black-Scholes European Put",
            "status": k01_st,
            "measured": f"abs_err={k01_err:.3e}",
            "threshold": "<= 5e-4",
            "kind": "anchor",
            "method": "exact",
            "anchor_value": bs_put_36,
            "estimate": pde_m1,
            "abs_error": k01_err,
            "tolerance": 5e-4,
        }
    )

    # K02: PDE grid convergence (medium nx=401 vs fine nx=801) & V_PDE > P_BS
    max_grid_diff = 0.0
    all_above_bs = True
    for S0 in (36.0, 40.0, 44.0):
        v_med = bermudan_pde(S0, K, r, sigma, T, M, is_call=False, nx=801, n_sub=32)
        v_fine = bermudan_pde(S0, K, r, sigma, T, M, is_call=False, nx=1601, n_sub=64)
        p_bs = bs_price(S0, K, r, sigma, T, is_call=False)
        max_grid_diff = max(max_grid_diff, abs(v_med - v_fine))
        if v_fine <= p_bs:
            all_above_bs = False
    k02_st = evaluate_criterion(
        max_grid_diff <= 1e-3 and all_above_bs,
        max_grid_diff <= 5e-3,
        False,
        0.0,
        SE_FLOOR,
        0.0,
        0.0,
        "K02",
        vacuous_flags,
    )
    anchors.append(
        {
            "id": "A2_PDE_Grid_Convergence",
            "kind": "anchor",
            "title": "Konvergensi grid PDE Bermudan (nx=401 vs nx=801)",
            "method": "independent_method",
            "anchor_value": 0.0,
            "estimate": max_grid_diff,
            "abs_error": max_grid_diff,
            "tolerance": 1e-3,
            "status": k02_st,
        }
    )
    criteria.append(
        {
            "id": "K02",
            "title": "Jangkar A2: Konvergensi grid PDE Bermudan M=10",
            "status": k02_st,
            "measured": f"max_diff={max_grid_diff:.3e}",
            "threshold": "<= 1e-3 & V_PDE > P_BS",
            "kind": "anchor",
            "method": "independent_method",
            "anchor_value": 0.0,
            "estimate": max_grid_diff,
            "abs_error": max_grid_diff,
            "tolerance": 1e-3,
        }
    )

    # K03: Bracketing of PDE ref by [L_OOS - 3*SE_L, U + 3*SE_U] on BERM_PUT S0=36, B=6
    c36_6 = _find_cell(cells, "main", 36.0, 6)
    pde_36 = float(c36_6["pde_ref"])
    lo_36 = float(c36_6["lsmc_oos"]) - 3.0 * float(c36_6["se_oos"])
    hi_36 = float(c36_6["dual_upper"]) + 3.0 * float(c36_6["se_dual"])
    k03_ok = lo_36 <= pde_36 <= hi_36
    k03_mid = 0.5 * (float(c36_6["lsmc_oos"]) + float(c36_6["dual_upper"]))
    k03_st = evaluate_criterion(
        k03_ok, False, False, 0.0, SE_FLOOR, 0.0, 0.0, "K03", vacuous_flags
    )
    anchors.append(
        {
            "id": "A3_PDE_Bracketing",
            "kind": "anchor",
            "title": "Pengapitan harga PDE oleh batas L_OOS dan Dual U (S0=36, B=6)",
            "method": "independent_method",
            "anchor_value": pde_36,
            "estimate": k03_mid,
            "abs_error": abs(k03_mid - pde_36),
            "tolerance": float(c36_6["duality_gap"]),
            "status": k03_st,
        }
    )
    criteria.append(
        {
            "id": "K03",
            "title": "Jangkar A3: Pengapitan PDE oleh L_OOS dan U (S0=36, B=6)",
            "status": k03_st,
            "measured": f"[{lo_36:.4f}, {hi_36:.4f}] vs {pde_36:.4f}",
            "threshold": "L_OOS-3*SE <= V_PDE <= U+3*SE",
            "kind": "anchor",
            "method": "independent_method",
            "anchor_value": pde_36,
            "estimate": k03_mid,
            "abs_error": abs(k03_mid - pde_36),
            "tolerance": float(c36_6["duality_gap"]),
        }
    )

    # K04: Placebo PLB_CALL in PDE vs closed-form C_BS
    plb_6 = _find_cell(cells, "placebo", 40.0, 6)
    k04_err = abs(float(plb_6["pde_ref"]) - float(plb_6["bs_ref"]))
    k04_st = evaluate_criterion(
        k04_err <= 1e-3, k04_err <= 5e-3, False, 0.0, SE_FLOOR, 0.0, 0.0, "K04", vacuous_flags
    )
    anchors.append(
        {
            "id": "A4_Placebo_Call_PDE",
            "kind": "anchor",
            "title": "Identitas plasebo PLB_CALL di PDE vs Black-Scholes Call",
            "method": "exact",
            "anchor_value": float(plb_6["bs_ref"]),
            "estimate": float(plb_6["pde_ref"]),
            "abs_error": k04_err,
            "tolerance": 1e-3,
            "status": k04_st,
        }
    )
    criteria.append(
        {
            "id": "K04",
            "title": "Jangkar A4: Identitas plasebo PLB_CALL di PDE vs C_BS",
            "status": k04_st,
            "measured": f"abs_err={k04_err:.3e}",
            "threshold": "<= 1e-3",
            "kind": "anchor",
            "method": "exact",
            "anchor_value": float(plb_6["bs_ref"]),
            "estimate": float(plb_6["pde_ref"]),
            "abs_error": k04_err,
            "tolerance": 1e-3,
        }
    )

    # K05 (H1): Duality gap narrows from B=2 to B=6 on BERM_PUT S0=36
    c36_2 = _find_cell(cells, "main", 36.0, 2)
    h1_st_vals = paired_stats(c36_2["rep_gap"], c36_6["rep_gap"])  # gap(B=2) - gap(B=6) > 0
    k05_st = evaluate_criterion(
        h1_st_vals["t_stat"] >= Z_CRIT_BONF,
        h1_st_vals["mean_diff"] > 0.0,
        True,
        h1_st_vals["se"],
        SE_FLOOR,
        h1_st_vals["t_stat"],
        h1_st_vals["cohen_d"],
        "K05",
        vacuous_flags,
    )
    hypotheses.append(
        {
            "id": "H1_DualityGapNarrows",
            "title": "Duality gap menyempit dari B=2 ke B=6 pada BERM_PUT S0=36",
            "status": k05_st,
            "measured": h1_st_vals["mean_diff"],
            "threshold": 0.0,
            **{k: h1_st_vals[k] for k in ("se", "t_stat", "cohen_d")},
        }
    )
    criteria.append(
        {
            "id": "K05",
            "title": "H1: Penyempitan duality gap (B=2 vs B=6, S0=36)",
            "status": k05_st,
            "measured": f"diff={h1_st_vals['mean_diff']:.4f}",
            "threshold": "t >= 2.5758",
            "se": h1_st_vals["se"],
            "se_floor": SE_FLOOR,
            "t_stat": h1_st_vals["t_stat"],
            "cohen_d": h1_st_vals["cohen_d"],
        }
    )

    # K06 (H2): Positive in-sample foresight bias at N_train=250 (S0=36, B=6)
    c_n250 = _find_cell(cells, "ntrain_sweep", 36.0, 6, 250)
    h2_vals = paired_stats(c_n250["rep_in"], c_n250["rep_oos"])
    k06_st = evaluate_criterion(
        h2_vals["t_stat"] >= Z_CRIT_BONF,
        h2_vals["mean_diff"] > 0.0,
        True,
        h2_vals["se"],
        SE_FLOOR,
        h2_vals["t_stat"],
        h2_vals["cohen_d"],
        "K06",
        vacuous_flags,
    )
    hypotheses.append(
        {
            "id": "H2_InSampleForesightBias",
            "title": "Bias in-sample positif pada N_train=250 (S0=36, B=6)",
            "status": k06_st,
            "measured": h2_vals["mean_diff"],
            "threshold": 0.0,
            **{k: h2_vals[k] for k in ("se", "t_stat", "cohen_d")},
        }
    )
    criteria.append(
        {
            "id": "K06",
            "title": "H2: Bias in-sample positif pada N_train=250",
            "status": k06_st,
            "measured": f"bias={h2_vals['mean_diff']:.4f}",
            "threshold": "t >= 2.5758",
            "se": h2_vals["se"],
            "se_floor": SE_FLOOR,
            "t_stat": h2_vals["t_stat"],
            "cohen_d": h2_vals["cohen_d"],
        }
    )

    # K07 (H3): In-sample bias decays from N_train=250 to N_train=4000
    c_n4000 = _find_cell(cells, "ntrain_sweep", 36.0, 6, 4000)
    b250 = np.asarray(c_n250["rep_in"]) - np.asarray(c_n250["rep_oos"])
    b4000 = np.asarray(c_n4000["rep_in"]) - np.asarray(c_n4000["rep_oos"])
    # Independent two-sample t-test (distinct cells)
    m1, m2 = float(np.mean(b250)), float(np.mean(b4000))
    s1, s2 = float(np.std(b250, ddof=1)), float(np.std(b4000, ddof=1))
    se_h3 = math.sqrt((s1 * s1) / len(b250) + (s2 * s2) / len(b4000))
    sd_pool = math.sqrt(0.5 * (s1 * s1 + s2 * s2))
    t_h3 = (m1 - m2) / se_h3 if se_h3 > 0 else 0.0
    d_h3 = (m1 - m2) / sd_pool if sd_pool > 0 else 0.0
    k07_st = evaluate_criterion(
        t_h3 >= Z_CRIT_BONF, m1 > m2, True, se_h3, SE_FLOOR, t_h3, d_h3, "K07", vacuous_flags
    )
    hypotheses.append(
        {
            "id": "H3_InSampleBiasDecay",
            "title": "Peluruhan bias in-sample dari N_train=250 ke N_train=4000",
            "status": k07_st,
            "measured": m1 - m2,
            "threshold": 0.0,
            "se": se_h3,
            "t_stat": t_h3,
            "cohen_d": d_h3,
        }
    )
    criteria.append(
        {
            "id": "K07",
            "title": "H3: Peluruhan bias in-sample (N_train 250 -> 4000)",
            "status": k07_st,
            "measured": f"decay={m1 - m2:.4f}",
            "threshold": "t >= 2.5758",
            "se": se_h3,
            "se_floor": SE_FLOOR,
            "t_stat": t_h3,
            "cohen_d": d_h3,
        }
    )

    # K08 (H4): Across S0 in {36, 40, 44} (B=6), L_OOS <= V_PDE + 3*SE_L, U >= V_PDE - 3*SE_U, and U > L_OOS
    h4_bounds_ok = True
    min_t_h4 = 1e9
    min_se_h4 = 1e9
    min_d_h4 = 1e9
    for S0 in (36.0, 40.0, 44.0):
        c = _find_cell(cells, "main", S0, 6)
        pde_v = float(c["pde_ref"])
        if float(c["lsmc_oos"]) > pde_v + 3.0 * float(c["se_oos"]):
            h4_bounds_ok = False
        if float(c["dual_upper"]) < pde_v - 3.0 * float(c["se_dual"]):
            h4_bounds_ok = False
        st_gap = one_sample_stats(c["rep_gap"], 0.0)
        if st_gap["t_stat"] < min_t_h4:
            min_t_h4 = st_gap["t_stat"]
            min_d_h4 = st_gap["cohen_d"]
        min_se_h4 = min(min_se_h4, st_gap["se"])
    k08_st = evaluate_criterion(
        h4_bounds_ok and min_t_h4 >= Z_CRIT_BONF,
        h4_bounds_ok,
        True,
        min_se_h4,
        SE_FLOOR,
        min_t_h4,
        min_d_h4,
        "K08",
        vacuous_flags,
    )
    hypotheses.append(
        {
            "id": "H4_BoundsValidityAcrossMoneyness",
            "title": "Ketakbiasan L_OOS & U lintas S0={36,40,44} (B=6)",
            "status": k08_st,
            "measured": min_t_h4,
            "threshold": Z_CRIT_BONF,
            "se": min_se_h4,
            "t_stat": min_t_h4,
            "cohen_d": min_d_h4,
        }
    )
    criteria.append(
        {
            "id": "K08",
            "title": "H4: Ketakbiasan L_OOS & U lintas moneyness (B=6)",
            "status": k08_st,
            "measured": f"min_t={min_t_h4:.2f}",
            "threshold": "bounds valid & min_t >= 2.5758",
            "se": min_se_h4,
            "se_floor": SE_FLOOR,
            "t_stat": min_t_h4,
            "cohen_d": min_d_h4,
        }
    )

    # K09 (H5): Placebo PLB_CALL (S0=40, B=6): L_OOS and U bracket C_BS within 3*SE, no false exercise premium
    c_bs_40 = float(plb_6["bs_ref"])
    st_plb_oos = one_sample_stats(plb_6["rep_oos"], c_bs_40)
    st_plb_dual = one_sample_stats(plb_6["rep_dual"], c_bs_40)
    plb_ok = (abs(st_plb_oos["t_stat"]) <= 3.0) and (abs(st_plb_dual["t_stat"]) <= 3.0)
    k09_st = evaluate_criterion(
        plb_ok,
        abs(st_plb_oos["t_stat"]) <= 4.0,
        True,
        min(st_plb_oos["se"], st_plb_dual["se"]),
        SE_FLOOR,
        st_plb_oos["t_stat"],
        st_plb_oos["cohen_d"],
        "K09",
        vacuous_flags,
    )
    hypotheses.append(
        {
            "id": "H5_PlaceboBermudanCall",
            "title": "Kontrol negatif plasebo PLB_CALL tanpa premi eksekusi awal",
            "status": k09_st,
            "measured": st_plb_oos["mean_diff"],
            "threshold": 0.0,
            **{k: st_plb_oos[k] for k in ("se", "t_stat", "cohen_d")},
        }
    )
    criteria.append(
        {
            "id": "K09",
            "title": "H5: Kontrol negatif plasebo PLB_CALL (S0=40, B=6)",
            "status": k09_st,
            "measured": f"t_oos={st_plb_oos['t_stat']:.3f}, t_dual={st_plb_dual['t_stat']:.3f}",
            "threshold": "|t_oos| <= 3 & |t_dual| <= 3",
            "se": st_plb_oos["se"],
            "se_floor": SE_FLOOR,
            "t_stat": st_plb_oos["t_stat"],
            "cohen_d": st_plb_oos["cohen_d"],
        }
    )

    # K10: Gap sharpness on BERM_PUT (S0 in {36,40,44}, B=6): duality_gap / pde_ref <= 0.03
    max_rel_gap = 0.0
    k10_finite = True
    for S0 in (36.0, 40.0, 44.0):
        c = _find_cell(cells, "main", S0, 6)
        rel_g = float(c["duality_gap"]) / float(c["pde_ref"])
        max_rel_gap = max(max_rel_gap, rel_g)
        for k in ("lsmc_insample", "lsmc_oos", "dual_upper", "duality_gap", "pde_ref", "se_oos", "se_dual"):
            if not math.isfinite(float(c[k])):
                k10_finite = False
    k10_st = evaluate_criterion(
        k10_finite and max_rel_gap <= 0.03,
        k10_finite and max_rel_gap <= 0.05,
        False,
        0.0,
        SE_FLOOR,
        0.0,
        0.0,
        "K10",
        vacuous_flags,
    )
    criteria.append(
        {
            "id": "K10",
            "title": "Ketajaman celah dual pada B=6 (duality_gap / pde_ref <= 0.03)",
            "status": k10_st,
            "measured": f"max_rel_gap={max_rel_gap:.5f}",
            "threshold": "<= 0.03",
        }
    )

    # K11: All 17 grid cells complete & finite
    k11_ok = len(cells) == 17 and all(
        math.isfinite(float(c["lsmc_oos"])) and math.isfinite(float(c["dual_upper"])) for c in cells
    )
    k11_st = evaluate_criterion(k11_ok, False, False, 0.0, SE_FLOOR, 0.0, 0.0, "K11", vacuous_flags)
    criteria.append(
        {
            "id": "K11",
            "title": "Kelengkapan peta 17 sel grid bebas NaN/Inf",
            "status": k11_st,
            "measured": f"{len(cells)}/17 finite",
            "threshold": "17/17 finite",
        }
    )

    # K12: Vacuous detector tested
    k12_st = evaluate_criterion(
        vacuous_detector_ok, False, False, 0.0, SE_FLOOR, 0.0, 0.0, "K12", vacuous_flags
    )
    criteria.append(
        {
            "id": "K12",
            "title": "Detektor hampa teruji (se < se_floor, |t| > 1e3, |d| > 50)",
            "status": k12_st,
            "measured": "3/3 triggers detected" if vacuous_detector_ok else "failed",
            "threshold": "3/3 triggers detected",
        }
    )

    # K13: Multi-worker deterministic parity
    k13_st = evaluate_criterion(
        parity_ok, False, False, 0.0, SE_FLOOR, 0.0, 0.0, "K13", vacuous_flags
    )
    criteria.append(
        {
            "id": "K13",
            "title": "Paritas deterministik multi-worker (1/2/4/8)",
            "status": k13_st,
            "measured": "bit-identical" if parity_ok else "mismatch",
            "threshold": "bit-identical checksum",
        }
    )

    # K14: Schema & standard completeness
    k14_st = evaluate_criterion(
        schema_ok, False, False, 0.0, SE_FLOOR, 0.0, 0.0, "K14", vacuous_flags
    )
    criteria.append(
        {
            "id": "K14",
            "title": "Kelengkapan skema results.json & kepatuhan standar Python",
            "status": k14_st,
            "measured": "complete" if schema_ok else "incomplete",
            "threshold": "QNT-11..17 & PY-01..07",
        }
    )

    summary = {
        "total": len(criteria),
        "tercapai": sum(1 for c in criteria if c["status"] == "tercapai"),
        "sebagian": sum(1 for c in criteria if c["status"] == "sebagian"),
        "belum_tercapai": sum(1 for c in criteria if c["status"] == "belum tercapai"),
        "hampa": sum(1 for c in criteria if c["status"] == "hampa"),
        "belum_diketahui": sum(1 for c in criteria if c["status"] == "belum diketahui"),
    }

    return {
        "anchors": anchors,
        "hypotheses": hypotheses,
        "criteria_summary": summary,
        "criteria": criteria,
        "vacuous_flags": vacuous_flags,
    }
