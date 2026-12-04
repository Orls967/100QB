"""Shift overlap, dialect coverage, and capacity-drop recovery curve modeling."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .registry import NUM_ENTITIES, NUM_LANG_PAIRS, Registry


@dataclass
class ShiftAvailabilityState:
    active_translators: int
    active_reviewers: int
    effective_svc_cap: float
    effective_rev_cap: float
    dialect_coverage_ratio: float


def compute_shift_availability(
    reg: Registry,
    step: int,
    cap_mult: float,
    overlap_disruption: bool,
    reviewer_outage: bool,
) -> ShiftAvailabilityState:
    """Compute per-tick active translators, reviewers, and dialect coverage."""
    shift_grp = reg.ent_eco_id % 3
    off_grp = (step // 90) % 3
    on_shift = shift_grp != off_grp

    if overlap_disruption and (step % 90) < 20:
        # D6_ScheduleOverlap causes simultaneous unavailability during shift handover
        on_shift = on_shift & ((np.arange(NUM_ENTITIES) % 4) != 0)

    active_mask = on_shift
    active_rev = int(np.count_nonzero(active_mask & (reg.ent_is_reviewer == 1)))
    active_trn = int(np.count_nonzero(active_mask & (reg.ent_is_reviewer == 0)))

    svc_cap = float(np.sum(reg.ent_base_cap[active_mask & (reg.ent_is_reviewer == 0)])) * cap_mult * 0.04
    rev_cap = float(active_rev) * cap_mult * 0.05
    if reviewer_outage:
        rev_cap *= 0.50

    covered_pairs = len(set(reg.ent_lang_pair[active_mask].tolist()))
    cov_ratio = covered_pairs / NUM_LANG_PAIRS
    return ShiftAvailabilityState(
        active_translators=active_trn,
        active_reviewers=active_rev,
        effective_svc_cap=svc_cap,
        effective_rev_cap=rev_cap,
        dialect_coverage_ratio=cov_ratio,
    )


def verify_shift_overlap_fixtures(reg: Registry) -> bool:
    """Verify D6_ScheduleOverlap and D4_ReviewerOutage reduce effective capacities."""
    base = compute_shift_availability(reg, step=5, cap_mult=1.0, overlap_disruption=False, reviewer_outage=False)
    ovlp = compute_shift_availability(reg, step=5, cap_mult=1.0, overlap_disruption=True, reviewer_outage=False)
    outg = compute_shift_availability(reg, step=5, cap_mult=1.0, overlap_disruption=False, reviewer_outage=True)
    if ovlp.effective_svc_cap >= base.effective_svc_cap:
        return False
    if outg.effective_rev_cap >= base.effective_rev_cap:
        return False
    return math.isfinite(base.dialect_coverage_ratio) and 0.0 < base.dialect_coverage_ratio <= 1.0
