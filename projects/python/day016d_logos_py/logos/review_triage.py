"""Risk-stratified blind review triage, second-reviewer escalation, and sampling audit."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np


@dataclass
class TriageDecision:
    flagged_primary: int
    escalated_second_reviewer: int
    sampled_qa: int
    expected_defect_reduction: float
    expected_latency_add_tick: float


def evaluate_risk_triage(
    completed_units: int,
    first_pass_q: float,
    doc_complexity: float,
    blind_review_boost: float,
    second_reviewer_cap: int,
) -> TriageDecision:
    """Stratify completed translation/interpreting units into blind review and second-reviewer tiers."""
    if completed_units <= 0:
        return TriageDecision(0, 0, 0, 0.0, 0.0)

    risk_score = max(0.0, min(1.0, (1.0 - first_pass_q) * 0.70 + doc_complexity * 0.45))
    primary_rate = min(0.95, 0.15 + 0.65 * risk_score + blind_review_boost * 0.50)
    flagged_primary = int(round(completed_units * primary_rate))
    flagged_primary = min(completed_units, max(0, flagged_primary))

    # Second-reviewer escalation for high-complexity or borderline items
    esc_rate = max(0.0, min(0.50, (risk_score - 0.30) * 0.60))
    escalated = min(second_reviewer_cap, int(round(flagged_primary * esc_rate)))
    sampled = max(1, completed_units // 10) if completed_units >= 10 else 0

    def_red = min(0.85, 0.25 + 0.40 * (flagged_primary / completed_units) + 0.15 * (escalated / max(1, flagged_primary)))
    lat_add = 0.8 + 1.5 * (flagged_primary / max(1, completed_units)) + 0.9 * (escalated / max(1, second_reviewer_cap))
    return TriageDecision(
        flagged_primary=flagged_primary,
        escalated_second_reviewer=escalated,
        sampled_qa=sampled,
        expected_defect_reduction=def_red,
        expected_latency_add_tick=lat_add,
    )


def verify_triage_fixtures() -> bool:
    """Verify higher complexity/lower quality triggers more primary & second-reviewer triage."""
    low_risk = evaluate_risk_triage(40, first_pass_q=0.92, doc_complexity=0.15, blind_review_boost=0.0, second_reviewer_cap=6)
    high_risk = evaluate_risk_triage(40, first_pass_q=0.58, doc_complexity=0.75, blind_review_boost=0.25, second_reviewer_cap=6)
    if high_risk.flagged_primary <= low_risk.flagged_primary:
        return False
    if high_risk.escalated_second_reviewer < low_risk.escalated_second_reviewer:
        return False
    if not (math.isfinite(high_risk.expected_defect_reduction) and math.isfinite(high_risk.expected_latency_add_tick)):
        return False
    return True
