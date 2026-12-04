"""Capacity-limited blind review queue and independent review conservation ledger."""

from __future__ import annotations

from dataclasses import dataclass


@dataclass
class ReviewLedger:
    flagged: int = 0
    completed: int = 0
    unresolved: int = 0
    expired: int = 0

    def residual(self) -> int:
        return self.flagged - (self.completed + self.unresolved + self.expired)


def ProcessBlindReviewQueue(
    new_flagged: int,
    pending_queue: int,
    review_cap: int,
    avg_first_pass_q: float,
    blind_review_boost: float,
    in_routing_delay: float,
    ledger: ReviewLedger,
) -> tuple[int, int, float, float]:
    """Process blind quality review queue with limited reviewer capacity.

    Returns (new_pending_queue, defects_remaining, postreview_defect_rate, review_wait_tick).
    """
    ledger.flagged += new_flagged
    total_due = pending_queue + new_flagged
    if total_due <= 0:
        return 0, 0, max(0.0, (1.0 - avg_first_pass_q) * 0.45), 0.8 + in_routing_delay

    completed_now = min(total_due, max(0, review_cap))
    ledger.completed += completed_now
    rem = total_due - completed_now

    expired_now = 0
    if rem > 4:
        expired_now = rem // 6
        rem -= expired_now
    ledger.expired += expired_now

    # Defect reduction from completed blind reviews vs unreviewed/expired items
    base_defect = max(0.01, 1.0 - avg_first_pass_q)
    reviewed_frac = completed_now / total_due
    defect_reduction = reviewed_frac * (0.45 + blind_review_boost)
    postreview_defect = max(0.002, base_defect * (1.0 - min(0.88, defect_reduction)))

    review_wait = 1.2 + 0.65 * (rem / max(1, review_cap)) + in_routing_delay * 0.6 + blind_review_boost * 2.8
    return rem, int(round(postreview_defect * 100.0)), postreview_defect, review_wait
