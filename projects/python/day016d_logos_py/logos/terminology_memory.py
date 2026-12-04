"""Synthetic terminology memory store, glossary consistency, and staleness penalty model."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .registry import NUM_LANG_PAIRS


@dataclass
class TerminologyStoreState:
    hit_rates: np.ndarray
    staleness: np.ndarray
    glossary_versions: np.ndarray
    total_hits: int = 0
    total_misses: int = 0
    stale_penalties: int = 0


def init_terminology_store() -> TerminologyStoreState:
    """Initialize per-language-pair synthetic terminology memory state."""
    return TerminologyStoreState(
        hit_rates=np.full(NUM_LANG_PAIRS, 0.35, dtype=np.float64),
        staleness=np.full(NUM_LANG_PAIRS, 0.05, dtype=np.float64),
        glossary_versions=np.ones(NUM_LANG_PAIRS, dtype=np.int32),
    )


def update_terminology_memory(
    state: TerminologyStoreState,
    demands: np.ndarray,
    doc_complexity: float,
    repeat_share: float,
    policy_active: bool,
) -> tuple[float, float]:
    """Update synthetic terminology hit rate and staleness penalty for one tick.

    Returns (consistency_bonus, staleness_penalty).
    """
    if not policy_active:
        return 0.0, 0.0

    total_dem = int(np.sum(demands))
    if total_dem <= 0:
        return 0.0, 0.0

    hits = int(round(total_dem * repeat_share * float(np.mean(state.hit_rates))))
    misses = max(0, total_dem - hits)
    state.total_hits += hits
    state.total_misses += misses

    # Glossary staleness increases with complexity spikes and decays when refreshed
    refresh_mask = demands >= np.mean(demands)
    state.hit_rates = np.clip(
        state.hit_rates + np.where(refresh_mask, 0.015 * (1.0 - state.hit_rates), -0.004 * state.hit_rates),
        0.10,
        0.92,
    )
    state.staleness = np.clip(
        state.staleness + 0.06 * doc_complexity - np.where(refresh_mask, 0.03, 0.0),
        0.01,
        0.65,
    )

    mean_stale = float(np.mean(state.staleness))
    if mean_stale > 0.25:
        state.stale_penalties += 1

    consistency_bonus = float(np.mean(state.hit_rates)) * repeat_share * 0.12
    stale_pen = mean_stale * doc_complexity * 0.10
    return consistency_bonus, stale_pen


def verify_terminology_fixtures() -> bool:
    """Verify terminology memory increases consistency on repeated docs and penalizes staleness."""
    st = init_terminology_store()
    dem = np.full(NUM_LANG_PAIRS, 4, dtype=np.int32)
    b_low, p_low = update_terminology_memory(st, dem, doc_complexity=0.10, repeat_share=0.70, policy_active=True)
    b_high, p_high = update_terminology_memory(st, dem, doc_complexity=0.80, repeat_share=0.70, policy_active=True)
    if not (math.isfinite(b_low) and math.isfinite(p_low) and math.isfinite(b_high) and math.isfinite(p_high)):
        return False
    return b_low > 0.0 and p_high > p_low
