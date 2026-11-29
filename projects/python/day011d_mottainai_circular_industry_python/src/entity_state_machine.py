"""Operational state transition rules for entities (READY, BUFFERED, HIGH_UTIL, AUDIT_WATCH)."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, Tuple


VALID_OP_STATES: Tuple[str, ...] = ("READY", "BUFFERED", "HIGH_UTIL", "AUDIT_WATCH")


@dataclass(frozen=True)
class StateTransitionResult:
    """Deterministic operational state transition for an entity."""

    prev_state: str
    next_state: str
    utilization_bp: int
    reject_rate_bp: int
    capacity_multiplier_bp: int


def transition_entity_state(
    prev_state: str,
    utilization_bp: int,
    reject_rate_bp: int,
) -> StateTransitionResult:
    """Compute next operational state based on capacity utilization and rejection rate."""
    if reject_rate_bp >= 2500:
        return StateTransitionResult(prev_state, "AUDIT_WATCH", utilization_bp, reject_rate_bp, 8200)
    if utilization_bp >= 8800:
        return StateTransitionResult(prev_state, "HIGH_UTIL", utilization_bp, reject_rate_bp, 9000)
    if utilization_bp <= 3500:
        return StateTransitionResult(prev_state, "BUFFERED", utilization_bp, reject_rate_bp, 10500)
    return StateTransitionResult(prev_state, "READY", utilization_bp, reject_rate_bp, 10000)


def audit_state_machine() -> Dict[str, object]:
    """Verify all 4 operational states are reachable and deterministic."""
    s_watch = transition_entity_state("READY", 5000, 3000)
    s_high = transition_entity_state("READY", 9200, 200)
    s_buf = transition_entity_state("READY", 2000, 100)
    s_ready = transition_entity_state("BUFFERED", 6000, 400)
    reachable = {s_watch.next_state, s_high.next_state, s_buf.next_state, s_ready.next_state}
    return {
        "valid_states": len(VALID_OP_STATES),
        "reachable_states": len(reachable),
        "all_reachable": reachable == set(VALID_OP_STATES),
    }
