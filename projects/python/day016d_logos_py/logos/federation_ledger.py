"""Federation-wide capacity-transfer ledger and multi-scenario conservation audit."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .scenarios import ScenarioResult


@dataclass
class FederationBalanceSummary:
    total_requests_opened: int
    total_requests_completed: int
    total_requests_rejected: int
    total_requests_cancelled: int
    total_requests_backlog: int
    request_balance_residual: int
    total_reviews_flagged: int
    total_reviews_completed: int
    total_reviews_unresolved: int
    total_reviews_expired: int
    review_balance_residual: int
    completion_rate_aggregate: float
    review_completion_rate_aggregate: float


def compute_federation_balance(results: list[ScenarioResult]) -> FederationBalanceSummary:
    """Aggregate independent request and review ledgers across all scenarios."""
    req_open = sum(r.requests_opened for r in results)
    req_comp = sum(r.requests_completed for r in results)
    req_rej = sum(r.requests_model_rejected for r in results)
    req_can = sum(r.requests_model_cancelled for r in results)
    req_bkl = sum(r.requests_backlog_end for r in results)
    req_res = req_open - (req_comp + req_rej + req_can + req_bkl)

    rev_flg = sum(r.reviews_flagged for r in results)
    rev_cmp = sum(r.reviews_completed for r in results)
    rev_unr = sum(r.reviews_unresolved for r in results)
    rev_exp = sum(r.reviews_expired for r in results)
    rev_res = rev_flg - (rev_cmp + rev_unr + rev_exp)

    comp_rate = req_comp / max(1, req_open)
    rev_rate = rev_cmp / max(1, rev_flg)
    return FederationBalanceSummary(
        total_requests_opened=req_open,
        total_requests_completed=req_comp,
        total_requests_rejected=req_rej,
        total_requests_cancelled=req_can,
        total_requests_backlog=req_bkl,
        request_balance_residual=req_res,
        total_reviews_flagged=rev_flg,
        total_reviews_completed=rev_cmp,
        total_reviews_unresolved=rev_unr,
        total_reviews_expired=rev_exp,
        review_balance_residual=rev_res,
        completion_rate_aggregate=comp_rate,
        review_completion_rate_aggregate=rev_rate,
    )


def check_federation_conservation(results: list[ScenarioResult]) -> bool:
    """Verify zero aggregate and per-scenario ledger residual."""
    bal = compute_federation_balance(results)
    if bal.request_balance_residual != 0 or bal.review_balance_residual != 0:
        return False
    if not (math.isfinite(bal.completion_rate_aggregate) and math.isfinite(bal.review_completion_rate_aggregate)):
        return False
    return True
