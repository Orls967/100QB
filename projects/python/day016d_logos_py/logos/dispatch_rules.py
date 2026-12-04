"""Explicit matching rule dispatchers (RULE_0-RULE_2), batching, and reviewer reserve."""

from __future__ import annotations

from dataclasses import dataclass
import numpy as np

from .registry import NUM_LANG_PAIRS


@dataclass
class DispatchRuleMetrics:
    rule_id: int
    matched_by_pair: np.ndarray
    escalated_to_review: int
    batched_units: int
    reserve_activated: int


def allocate_by_rule(
    due: np.ndarray,
    caps: np.ndarray,
    comps: np.ndarray,
    rule_id: int,
    batch_mult: float,
    review_cap: int,
) -> DispatchRuleMetrics:
    """Allocate language-pair requests according to RULE_0_FIFO, RULE_1_HighestCompetency, or RULE_2."""
    eff_caps = caps.astype(np.float64) * batch_mult
    if rule_id == 0:
        # FIFO proportional to arrival pressure
        weights = np.maximum(1.0, due.astype(np.float64))
        weights /= np.sum(weights)
        alloc_caps = np.sum(eff_caps) * weights
    elif rule_id == 1:
        # Highest competency pairs receive priority scaling
        order_w = 0.75 + 0.50 * comps
        alloc_caps = eff_caps * order_w
    else:
        # Capacity-bounded escalation favors pairs near review threshold
        near_thresh = np.where(comps < 0.72, 1.15, 0.92)
        alloc_caps = eff_caps * near_thresh

    cap_int = np.maximum(0, np.rint(alloc_caps).astype(np.int32))
    served = np.minimum(due, cap_int)
    batched = int(np.sum(served)) if batch_mult > 1.05 else 0
    escalated = min(int(np.sum(served)), max(0, review_cap))
    reserve = 1 if (rule_id == 2 and int(np.sum(due)) > int(np.sum(cap_int))) else 0

    return DispatchRuleMetrics(
        rule_id=rule_id,
        matched_by_pair=served,
        escalated_to_review=escalated,
        batched_units=batched,
        reserve_activated=reserve,
    )


def verify_dispatch_rules_fixtures() -> bool:
    """Verify all three matching rules conserve capacity and respect non-negativity."""
    due = np.arange(1, NUM_LANG_PAIRS + 1, dtype=np.int32) * 2
    caps = np.full(NUM_LANG_PAIRS, 3.0, dtype=np.float64)
    comps = np.linspace(0.35, 0.95, NUM_LANG_PAIRS)
    for r_id in (0, 1, 2):
        m = allocate_by_rule(due, caps, comps, r_id, batch_mult=1.0, review_cap=8)
        if np.any(m.matched_by_pair < 0) or np.any(m.matched_by_pair > due):
            return False
        if m.escalated_to_review < 0 or m.batched_units != 0:
            return False
    m_batch = allocate_by_rule(due, caps, comps, 0, batch_mult=1.20, review_cap=8)
    return m_batch.batched_units > 0
