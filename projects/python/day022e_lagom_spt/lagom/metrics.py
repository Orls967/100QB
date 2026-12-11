"""Per-cell and per-portfolio summary metric extraction and paired statistics."""

from __future__ import annotations

import math

import numpy as np

from lagom.market import PORTFOLIO_NAMES


def summarize_portfolio_metrics(sim_out: dict[str, dict[str, np.ndarray | float]]) -> dict[str, dict[str, float]]:
    """Compute required domain metrics for M, EW, DW25, DW50, DW75 on one cell."""
    diag = sim_out["_diag"]
    hhi_mean = float(np.mean(diag["hhi_final"]))
    cvar_mean = float(np.mean(diag["cross_var_final"]))
    maxw_mean = float(np.mean(diag["max_w_final"]))
    xvar_mean = float(np.mean(diag["cross_var_x_final"]))
    xvar_se = float(np.std(diag["cross_var_x_final"], ddof=1) / math.sqrt(len(diag["cross_var_x_final"])))

    res: dict[str, dict[str, float]] = {
        "_diag": {
            "wealth_step_res_max": float(diag["wealth_step_res_max"]),
            "min_wealth": float(diag["min_wealth"]),
            "cross_var_x_mean": xvar_mean,
            "cross_var_x_se": xvar_se,
        }
    }

    for name in PORTFOLIO_NAMES:
        p = sim_out[name]
        rg = p["rel_growth"]
        n_r = len(rg)
        rg_mean = float(np.mean(rg))
        rg_se = float(np.std(rg, ddof=1) / math.sqrt(n_r)) if n_r > 1 else 0.0
        res[name] = {
            "rel_growth_mean": rg_mean,
            "rel_growth_se": rg_se,
            "rel_growth_prob_pos": float(np.mean(rg > 0.0)),
            "log_diversity_change_mean": float(np.mean(p["div_chg"])),
            "integrated_excess_growth_mean": float(np.mean(p["int_gamma"])),
            "identity_residual_mean": float(np.mean(p["identity_residual"])),
            "turnover_weekly_mean": float(np.mean(p["turnover_weekly"])),
            "market_hhi_final_mean": hhi_mean,
            "logcap_crosssec_var_final_mean": cvar_mean,
            "max_weight_final_mean": maxw_mean,
        }

    # Pathwise ordering counts for H4 on this cell
    res["_h4_counts"] = {
        "n_paths": float(len(sim_out["EW"]["rel_growth"])),
        "ew_gt_dw25": float(np.sum(sim_out["EW"]["rel_growth"] > sim_out["DW25"]["rel_growth"])),
        "dw25_gt_dw50": float(np.sum(sim_out["DW25"]["rel_growth"] > sim_out["DW50"]["rel_growth"])),
        "dw50_gt_dw75": float(np.sum(sim_out["DW50"]["rel_growth"] > sim_out["DW75"]["rel_growth"])),
    }
    return res
