"""Sensitivity sweeps, policy Pareto frontier, equity decomposition, and ecosystem analytics."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Sequence, Tuple
import numpy as np

from config import (
    CONTRACT_RULES,
    DISRUPTION_PROFILES,
    ECOSYSTEMS,
    NUM_CONTRACT_RULE,
    NUM_DISRUPTION,
    NUM_ECOSYSTEMS,
    NUM_POLICIES,
    NUM_QUALITY_REGIME,
    NUM_RLOG_CAP,
    NUM_VIRGIN_PRICE,
    QUALITY_REGIMES,
    RLOG_CAPACITIES,
    VIRGIN_PRICE_REGIMES,
)
from interactions import ScenarioEvalResult
from policies import POLICY_SPECS


@dataclass(frozen=True)
class FactorSliceSummary:
    factor_name: str
    level_idx: int
    level_label: str
    count: int
    mean_recovery_ratio: float
    mean_reject_ratio: float
    mean_quality_loss_ratio: float
    mean_cost_k: float
    mean_cap_util: float
    mean_synth_emission_t: float
    mean_virgin_saved_t: float
    mean_equity_gini: float


def compute_factor_sweep(
    results: Sequence[ScenarioEvalResult],
    factor_name: str,
    extractor,
    labels: Sequence[str],
) -> List[FactorSliceSummary]:
    """Aggregate scenario metrics by a given factorial dimension."""
    n_levels = len(labels)
    buckets: List[List[ScenarioEvalResult]] = [[] for _ in range(n_levels)]
    for r in results:
        buckets[extractor(r)].append(r)

    out: List[FactorSliceSummary] = []
    for idx, lbl in enumerate(labels):
        sub = buckets[idx]
        c = max(1, len(sub))
        out.append(
            FactorSliceSummary(
                factor_name=factor_name,
                level_idx=idx,
                level_label=lbl,
                count=len(sub),
                mean_recovery_ratio=round(sum(x.recovery_ratio for x in sub) / c, 6),
                mean_reject_ratio=round(sum(x.reject_ratio for x in sub) / c, 6),
                mean_quality_loss_ratio=round(sum(x.quality_loss_ratio for x in sub) / c, 6),
                mean_cost_k=round(sum(x.total_cost_k for x in sub) / c, 3),
                mean_cap_util=round(sum(x.cap_util_ratio for x in sub) / c, 6),
                mean_synth_emission_t=round(sum(x.synth_emission_t for x in sub) / c, 3),
                mean_virgin_saved_t=round(sum(x.virgin_emission_saved_t for x in sub) / c, 3),
                mean_equity_gini=round(sum(x.equity_gini for x in sub) / c, 6),
            )
        )
    return out


def compute_all_sensitivity_sweeps(results: Sequence[ScenarioEvalResult]) -> Dict[str, List[Dict[str, object]]]:
    """Compute sensitivity sweeps across all 6 factorial dimensions."""
    sweeps = {
        "disruption": compute_factor_sweep(results, "disruption", lambda r: r.dis_id, [x[0] for x in DISRUPTION_PROFILES]),
        "quality_regime": compute_factor_sweep(results, "quality_regime", lambda r: r.qual_id, [x[0] for x in QUALITY_REGIMES]),
        "virgin_price": compute_factor_sweep(results, "virgin_price", lambda r: r.vpr_id, [x[0] for x in VIRGIN_PRICE_REGIMES]),
        "rlog_capacity": compute_factor_sweep(results, "rlog_capacity", lambda r: r.rlog_id, [x[0] for x in RLOG_CAPACITIES]),
        "contract_rule": compute_factor_sweep(results, "contract_rule", lambda r: r.cont_id, [x[0] for x in CONTRACT_RULES]),
        "policy": compute_factor_sweep(results, "policy", lambda r: r.pol_id, [p.code for p in POLICY_SPECS]),
    }
    return {k: [s.__dict__ for s in v] for k, v in sweeps.items()}


def compute_policy_pareto_frontier(results: Sequence[ScenarioEvalResult]) -> List[Dict[str, object]]:
    """Identify non-dominated policies on (max recovery_ratio, min total_cost_k)."""
    pol_stats = compute_factor_sweep(results, "policy", lambda r: r.pol_id, [p.code for p in POLICY_SPECS])
    frontier: List[Dict[str, object]] = []
    for p in pol_stats:
        dominated = any(
            (q.mean_recovery_ratio >= p.mean_recovery_ratio and q.mean_cost_k <= p.mean_cost_k)
            and (q.mean_recovery_ratio > p.mean_recovery_ratio or q.mean_cost_k < p.mean_cost_k)
            for q in pol_stats
        )
        frontier.append({
            "policy_id": p.level_idx,
            "policy_code": p.level_label,
            "mean_recovery_ratio": p.mean_recovery_ratio,
            "mean_cost_k": p.mean_cost_k,
            "mean_virgin_saved_t": p.mean_virgin_saved_t,
            "pareto_optimal": not dominated,
        })
    return frontier


def compute_ecosystem_dispersion(eco_ratios: Sequence[float]) -> Dict[str, float]:
    """Compute cross-ecosystem dispersion and range statistics."""
    arr = np.array(eco_ratios, dtype=np.float64)
    return {
        "min_recovery": round(float(arr.min()), 6),
        "max_recovery": round(float(arr.max()), 6),
        "mean_recovery": round(float(arr.mean()), 6),
        "std_recovery": round(float(arr.std(ddof=1)), 6),
        "iqr_recovery": round(float(np.percentile(arr, 75) - np.percentile(arr, 25)), 6),
    }
