"""Queue analytics, Little's Law consistency, and batching latency diagnostics."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .scenarios import ScenarioResult


@dataclass
class QueueStabilitySummary:
    mean_throughput: float
    mean_wait_med: float
    mean_wait_p95: float
    mean_review_p95: float
    littles_law_implied_wip: float
    mean_observed_backlog: float
    backlog_ratio: float
    is_finite: bool


def compute_queue_stability(results: list[ScenarioResult]) -> QueueStabilitySummary:
    """Compute aggregate queue stability and Little's Law implied WIP across scenarios."""
    if not results:
        return QueueStabilitySummary(0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, True)
    thr = np.array([r.requests_completed_per_tick for r in results], dtype=np.float64)
    w_med = np.array([r.request_wait_median_tick for r in results], dtype=np.float64)
    w_p95 = np.array([r.request_wait_p95_tick for r in results], dtype=np.float64)
    rev_p95 = np.array([r.review_wait_p95_tick for r in results], dtype=np.float64)
    bklg = np.array([float(r.backlog_requests) for r in results], dtype=np.float64)
    opened = np.array([float(max(1, r.requests_opened)) for r in results], dtype=np.float64)

    mean_thr = float(math.fsum(thr.tolist()) / len(thr))
    mean_w_med = float(math.fsum(w_med.tolist()) / len(w_med))
    mean_w_p95 = float(math.fsum(w_p95.tolist()) / len(w_p95))
    mean_rev_p95 = float(math.fsum(rev_p95.tolist()) / len(rev_p95))
    implied_wip = mean_thr * mean_w_med
    mean_bklg = float(math.fsum(bklg.tolist()) / len(bklg))
    bklg_ratio = float(math.fsum((bklg / opened).tolist()) / len(bklg))

    ok = all(
        math.isfinite(x)
        for x in (mean_thr, mean_w_med, mean_w_p95, mean_rev_p95, implied_wip, mean_bklg, bklg_ratio)
    )
    return QueueStabilitySummary(
        mean_throughput=mean_thr,
        mean_wait_med=mean_w_med,
        mean_wait_p95=mean_w_p95,
        mean_review_p95=mean_rev_p95,
        littles_law_implied_wip=implied_wip,
        mean_observed_backlog=mean_bklg,
        backlog_ratio=bklg_ratio,
        is_finite=ok,
    )


def compute_wait_quantiles(waits: np.ndarray) -> dict[str, float]:
    """Compute exact wait-time quantiles (p10, p25, p50, p75, p90, p95, p99)."""
    if waits.size == 0:
        return {"p10": 0.0, "p25": 0.0, "p50": 0.0, "p75": 0.0, "p90": 0.0, "p95": 0.0, "p99": 0.0}
    qs = np.percentile(waits, [10, 25, 50, 75, 90, 95, 99])
    return {
        "p10": float(qs[0]),
        "p25": float(qs[1]),
        "p50": float(qs[2]),
        "p75": float(qs[3]),
        "p90": float(qs[4]),
        "p95": float(qs[5]),
        "p99": float(qs[6]),
    }


def group_metrics_by_disruption(results: list[ScenarioResult]) -> dict[str, dict[str, float]]:
    """Aggregate throughput, quality, defect, and backlog by disruption profile D0-D9."""
    buckets: dict[str, list[ScenarioResult]] = {}
    for r in results:
        buckets.setdefault(r.dis_code, []).append(r)
    out: dict[str, dict[str, float]] = {}
    for code, rows in sorted(buckets.items()):
        n = len(rows)
        out[code] = {
            "count": float(n),
            "mean_fpq": math.fsum(x.first_pass_quality_rate for x in rows) / n,
            "mean_defect": math.fsum(x.postreview_defect_rate for x in rows) / n,
            "mean_throughput": math.fsum(x.requests_completed_per_tick for x in rows) / n,
            "mean_req_wait_p95": math.fsum(x.request_wait_p95_tick for x in rows) / n,
            "mean_rev_wait_p95": math.fsum(x.review_wait_p95_tick for x in rows) / n,
            "mean_backlog": math.fsum(float(x.backlog_requests) for x in rows) / n,
        }
    return out


def group_metrics_by_training_regime(results: list[ScenarioResult]) -> dict[str, dict[str, float]]:
    """Aggregate competency quality and training-unit intensity by TR_0-TR_5."""
    buckets: dict[str, list[ScenarioResult]] = {}
    for r in results:
        buckets.setdefault(r.tr_code, []).append(r)
    out: dict[str, dict[str, float]] = {}
    for code, rows in sorted(buckets.items()):
        n = len(rows)
        out[code] = {
            "count": float(n),
            "mean_fpq": math.fsum(x.first_pass_quality_rate for x in rows) / n,
            "mean_throughput": math.fsum(x.requests_completed_per_tick for x in rows) / n,
            "mean_training_units_per_100": math.fsum(x.training_units_per_100_requests for x in rows) / n,
        }
    return out


def verify_ledger_totals(results: list[ScenarioResult]) -> tuple[bool, int, int]:
    """Verify request and review conservation across all ScenarioResult rows."""
    req_bad = 0
    rev_bad = 0
    for r in results:
        req_sum = r.requests_completed + r.requests_model_rejected + r.requests_model_cancelled + r.requests_backlog_end
        if req_sum != r.requests_opened or r.request_residual != 0:
            req_bad += 1
        rev_sum = r.reviews_completed + r.reviews_unresolved + r.reviews_expired
        if rev_sum != r.reviews_flagged or r.review_residual != 0:
            rev_bad += 1
    return (req_bad == 0 and rev_bad == 0), req_bad, rev_bad
