"""Synthetic circularity indicators: MCI-like score, cascade retention, and equity."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, Sequence
import numpy as np

from interactions import ScenarioEvalResult


@dataclass(frozen=True)
class CircularityScorecard:
    """Synthetic circularity indicators for a scenario or policy aggregate."""

    material_circularity_index: float
    cascade_retention_ratio: float
    virgin_displacement_efficiency: float
    contamination_rejection_drag: float
    capacity_headroom_ratio: float


def compute_circularity_scorecard(res: ScenarioEvalResult) -> CircularityScorecard:
    """Compute synthetic circularity scorecard from scenario evaluation result."""
    mat_in = max(1, res.mat_in_kg)
    useful = res.reused_kg + res.recovered_kg
    reuse_bonus = (res.reused_kg * 1.15 + res.recovered_kg * 0.90) / mat_in
    mci = max(0.0, min(1.0, 0.10 + 0.90 * min(1.0, reuse_bonus) - 0.15 * res.reject_ratio))
    cascade = round(res.reused_kg / max(1, useful), 6)
    v_eff = round(res.virgin_displaced_kg / max(1, useful), 6)
    drag = round(res.reject_ratio + res.quality_loss_ratio, 6)
    headroom = round(max(0.0, 1.0 - res.cap_util_ratio), 6)
    return CircularityScorecard(
        material_circularity_index=round(mci, 6),
        cascade_retention_ratio=cascade,
        virgin_displacement_efficiency=v_eff,
        contamination_rejection_drag=drag,
        capacity_headroom_ratio=headroom,
    )


def summarize_policy_scorecards(results: Sequence[ScenarioEvalResult]) -> Dict[int, CircularityScorecard]:
    """Compute mean circularity scorecard per policy ID (0..8)."""
    by_pol: Dict[int, list[CircularityScorecard]] = {}
    for r in results:
        by_pol.setdefault(r.pol_id, []).append(compute_circularity_scorecard(r))

    out: Dict[int, CircularityScorecard] = {}
    for pid, cards in sorted(by_pol.items()):
        n = max(1, len(cards))
        out[pid] = CircularityScorecard(
            material_circularity_index=round(sum(c.material_circularity_index for c in cards) / n, 6),
            cascade_retention_ratio=round(sum(c.cascade_retention_ratio for c in cards) / n, 6),
            virgin_displacement_efficiency=round(sum(c.virgin_displacement_efficiency for c in cards) / n, 6),
            contamination_rejection_drag=round(sum(c.contamination_rejection_drag for c in cards) / n, 6),
            capacity_headroom_ratio=round(sum(c.capacity_headroom_ratio for c in cards) / n, 6),
        )
    return out
