"""Anti-vacuous checks, finite bounds audit, and replay verification."""

from __future__ import annotations

import math
from typing import Dict, List, Sequence

from config import EXPECTED_DIRECTED_PAIRS, NUM_ECOSYSTEMS
from interactions import ScenarioEvalResult


def check_finite_and_bounds(results: Sequence[ScenarioEvalResult]) -> Dict[str, object]:
    """Verify all metrics across all scenarios are finite and within physical/model bounds."""
    non_finite = 0
    out_of_bounds = 0
    unbalanced = 0
    pair_mismatch = 0

    for r in results:
        vals = (
            r.recovery_ratio,
            r.reject_ratio,
            r.quality_loss_ratio,
            r.total_cost_k,
            r.cap_util_ratio,
            r.synth_emission_t,
            r.virgin_emission_saved_t,
            r.avg_match_steps,
            r.equity_gini,
        )
        if any(not math.isfinite(v) for v in vals):
            non_finite += 1
        if not (0.0 <= r.recovery_ratio <= 1.0 and 0.0 <= r.reject_ratio <= 1.0 and 0.0 <= r.cap_util_ratio <= 1.0):
            out_of_bounds += 1
        if r.balance_residual_kg != 0:
            unbalanced += 1
        if r.expected_pairs != EXPECTED_DIRECTED_PAIRS or r.observed_pairs != EXPECTED_DIRECTED_PAIRS or r.missing_pairs != 0 or r.self_pairs != 0:
            pair_mismatch += 1

    return {
        "checked_scenarios": len(results),
        "non_finite": non_finite,
        "out_of_bounds": out_of_bounds,
        "unbalanced": unbalanced,
        "pair_mismatch": pair_mismatch,
        "all_ok": (non_finite == 0 and out_of_bounds == 0 and unbalanced == 0 and pair_mismatch == 0),
    }


def run_anti_vacuous_audit(
    results: Sequence[ScenarioEvalResult],
    eco_ratios: Sequence[float],
    pol_means: Sequence[float],
) -> List[str]:
    """Detect degenerate/vacuous outcomes (constant benchmarks, zero variance, etc.)."""
    flags: List[str] = []
    if len(results) > 1:
        rec_vals = {round(r.recovery_ratio, 6) for r in results}
        if len(rec_vals) <= 1:
            flags.append("VACUOUS_CONSTANT_SCENARIO_RECOVERY")
    if len({round(x, 4) for x in eco_ratios}) < 4:
        flags.append("VACUOUS_ECOSYSTEM_COLLAPSE")
    if len({round(x, 4) for x in pol_means}) < 3:
        flags.append("VACUOUS_POLICY_INDIFFERENCE")
    if max(eco_ratios) <= 0.0:
        flags.append("VACUOUS_ZERO_RECOVERY")
    return flags
