"""336-step temporal scheduler and step-level interaction load analyzer."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, Tuple
import numpy as np

from config import EXPECTED_DIRECTED_PAIRS, NUM_STEPS
from interactions import AllPairsTables


@dataclass(frozen=True)
class TemporalScheduleAudit:
    """Verification of deterministic 336-step interaction distribution."""

    num_steps: int
    total_pairs: int
    min_pairs_per_step: int
    max_pairs_per_step: int
    mean_pairs_per_step: float
    all_steps_active: bool
    peak_offer_kg_step: int
    trough_offer_kg_step: int


def analyze_temporal_schedule(tables: AllPairsTables) -> TemporalScheduleAudit:
    """Analyze distribution of the 295,392 directed pairs across 336 time steps."""
    step_counts = np.bincount(tables.pair_step, minlength=NUM_STEPS)
    step_offers = np.bincount(tables.pair_step, weights=tables.base_offer_kg, minlength=NUM_STEPS)
    min_c = int(step_counts.min())
    max_c = int(step_counts.max())
    return TemporalScheduleAudit(
        num_steps=NUM_STEPS,
        total_pairs=int(step_counts.sum()),
        min_pairs_per_step=min_c,
        max_pairs_per_step=max_c,
        mean_pairs_per_step=round(float(step_counts.mean()), 3),
        all_steps_active=(min_c > 0 and int(step_counts.sum()) == EXPECTED_DIRECTED_PAIRS),
        peak_offer_kg_step=int(np.argmax(step_offers)),
        trough_offer_kg_step=int(np.argmin(step_offers)),
    )


def compute_step_series(tables: AllPairsTables) -> Dict[str, Tuple[int, ...]]:
    """Return 336-element tuples of pair counts and base offer kg per step."""
    counts = np.bincount(tables.pair_step, minlength=NUM_STEPS).astype(np.int64)
    offers = np.bincount(tables.pair_step, weights=tables.base_offer_kg, minlength=NUM_STEPS).astype(np.int64)
    return {
        "counts": tuple(int(x) for x in counts),
        "offers_kg": tuple(int(x) for x in offers),
    }
