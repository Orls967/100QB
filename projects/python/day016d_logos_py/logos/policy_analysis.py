"""Cross-policy sensitivity matrix, non-monotonicity detector, and capacity ceiling check."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .model import POLICIES
from .scenarios import ScenarioResult


@dataclass
class PolicyTradeoffPair:
    policy: str
    improved_metric: str
    improved_delta: float
    worsened_metric: str
    worsened_delta: float
    is_non_monotonic: bool


def detect_policy_tradeoffs(crn_policies: list[dict]) -> list[PolicyTradeoffPair]:
    """Detect non-monotonic trade-offs where a policy improves one metric while worsening another."""
    if len(crn_policies) != 9:
        return []
    ctrl = crn_policies[0]
    out: list[PolicyTradeoffPair] = []
    for p in range(1, 9):
        cur = crn_policies[p]
        dq = cur["mean_first_pass_quality"] - ctrl["mean_first_pass_quality"]
        ddef = cur["mean_postreview_defect"] - ctrl["mean_postreview_defect"]
        dthr = cur["mean_completed_per_tick"] - ctrl["mean_completed_per_tick"]
        dw = cur["mean_request_wait_median"] - ctrl["mean_request_wait_median"]
        drevw = cur["mean_review_wait_p95"] - ctrl["mean_review_wait_p95"]

        gains: list[tuple[str, float]] = []
        losses: list[tuple[str, float]] = []
        if dq > 0.002:
            gains.append(("first_pass_quality", dq))
        elif dq < -0.002:
            losses.append(("first_pass_quality", dq))
        if ddef < -0.002:
            gains.append(("postreview_defect_reduction", -ddef))
        elif ddef > 0.002:
            losses.append(("postreview_defect_increase", ddef))
        if dthr > 0.02:
            gains.append(("completed_per_tick", dthr))
        elif dthr < -0.02:
            losses.append(("completed_per_tick_drop", dthr))
        if dw > 0.15:
            losses.append(("request_wait_median", dw))
        if drevw > 0.15:
            losses.append(("review_wait_p95", drevw))

        if gains and losses:
            best_g = max(gains, key=lambda x: x[1])
            worst_l = max(losses, key=lambda x: abs(x[1]))
            out.append(
                PolicyTradeoffPair(
                    policy=cur["policy"],
                    improved_metric=best_g[0],
                    improved_delta=round(best_g[1], 6),
                    worsened_metric=worst_l[0],
                    worsened_delta=round(worst_l[1], 6),
                    is_non_monotonic=True,
                )
            )
    return out


def compute_policy_dispersion(results: list[ScenarioResult]) -> dict[str, float]:
    """Compute cross-policy standard deviation of scenario means."""
    buckets: dict[str, list[float]] = {p.code: [] for p in POLICIES}
    for r in results:
        if r.pol_code in buckets:
            buckets[r.pol_code].append(r.first_pass_quality_rate)
    means = [math.fsum(v) / len(v) for v in buckets.values() if v]
    if len(means) < 2:
        return {"policy_fpq_std": 0.0, "policy_fpq_span": 0.0}
    arr = np.asarray(means, dtype=np.float64)
    return {"policy_fpq_std": float(np.std(arr)), "policy_fpq_span": float(np.max(arr) - np.min(arr))}


def verify_tradeoff_detector_fixture() -> bool:
    """Verify non-monotonic trade-off detector identifies opposing metric movements."""
    mock = [
        {"policy": "POL_0", "mean_first_pass_quality": 0.80, "mean_postreview_defect": 0.08, "mean_completed_per_tick": 20.0, "mean_request_wait_median": 3.5, "mean_review_wait_p95": 1.5},
        {"policy": "POL_1", "mean_first_pass_quality": 0.85, "mean_postreview_defect": 0.06, "mean_completed_per_tick": 19.0, "mean_request_wait_median": 4.8, "mean_review_wait_p95": 1.5},
    ] + [
        {"policy": f"POL_{k}", "mean_first_pass_quality": 0.80, "mean_postreview_defect": 0.08, "mean_completed_per_tick": 20.0, "mean_request_wait_median": 3.5, "mean_review_wait_p95": 1.5}
        for k in range(2, 9)
    ]
    trades = detect_policy_tradeoffs(mock)
    return len(trades) == 1 and trades[0].policy == "POL_1" and trades[0].is_non_monotonic


def evaluate_pol8_interaction_stress(crn_policies: list[dict]) -> dict[str, float | str | bool]:
    """Evaluate POL_8 = POL_1 + POL_2 interaction on rare-pair quality and defect reduction."""
    if len(crn_policies) != 9:
        return {"valid": False, "regime": "invalid"}
    c0 = crn_policies[0]
    c1 = crn_policies[1]
    c2 = crn_policies[2]
    c8 = crn_policies[8]

    add_fpq = (c1["mean_first_pass_quality"] - c0["mean_first_pass_quality"]) + (
        c2["mean_first_pass_quality"] - c0["mean_first_pass_quality"]
    )
    obs_fpq = c8["mean_first_pass_quality"] - c0["mean_first_pass_quality"]
    int_fpq = obs_fpq - add_fpq

    add_def = (c1["mean_postreview_defect"] - c0["mean_postreview_defect"]) + (
        c2["mean_postreview_defect"] - c0["mean_postreview_defect"]
    )
    obs_def = c8["mean_postreview_defect"] - c0["mean_postreview_defect"]
    int_def = obs_def - add_def

    regime = "synergy" if int_fpq > 0.002 else ("subadditive_shared_cap" if int_fpq < -0.002 else "near_additive")
    return {
        "valid": math.isfinite(int_fpq) and math.isfinite(int_def),
        "fpq_additive_exp": round(add_fpq, 6),
        "fpq_observed": round(obs_fpq, 6),
        "fpq_interaction": round(int_fpq, 6),
        "defect_interaction": round(int_def, 6),
        "regime": regime,
    }


def verify_pol8_interaction_stress_fixture() -> bool:
    """Verify POL_8 interaction stress evaluator classifies subadditive shared-cap correctly."""
    mock = [
        {"policy": "POL_0", "mean_first_pass_quality": 0.80, "mean_postreview_defect": 0.08},
        {"policy": "POL_1", "mean_first_pass_quality": 0.84, "mean_postreview_defect": 0.06},
        {"policy": "POL_2", "mean_first_pass_quality": 0.80, "mean_postreview_defect": 0.04},
    ] + [{"policy": f"POL_{k}", "mean_first_pass_quality": 0.80, "mean_postreview_defect": 0.08} for k in range(3, 8)] + [
        {"policy": "POL_8", "mean_first_pass_quality": 0.83, "mean_postreview_defect": 0.045},
    ]
    res = evaluate_pol8_interaction_stress(mock)
    return bool(res["valid"]) and res["regime"] == "subadditive_shared_cap"
