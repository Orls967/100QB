"""Hand-calculated fixtures, metric column audits, and logical line counter."""

from __future__ import annotations

import math
from pathlib import Path
import numpy as np

from .capability import UpdateSaturatingCompetency
from .model import POLICIES, BuildDirectedLanguagePairGraph, RequestLedger
from .quality_queue import ProcessBlindReviewQueue, ReviewLedger
from .registry import NUM_LANG_PAIRS
from .scenarios import ScenarioResult


def check_hand_fixtures() -> bool:
    """Verify hand-calculated fixtures for saturating training, review queue, and bipartite graph."""
    # Fixture 1: Saturating competency gain = eta * effort * (1 - c) - decay
    comp = np.array([0.40, 0.80], dtype=np.float64)
    rare = np.array([True, False], dtype=bool)
    upd, t_units, shrink = UpdateSaturatingCompetency(
        comp, effort=0.20, eta=0.15, cap_penalty=0.20, rare_mask=rare, rare_boost=1.0, training_window_mult=1.0, decay_rate=0.0
    )
    # Expected: [0.40 + 0.15*0.20*0.60, 0.80 + 0.15*0.14*0.20] = [0.418, 0.8042]
    if abs(float(upd[0]) - 0.418) > 1e-9 or abs(float(upd[1]) - 0.8042) > 1e-9:
        return False
    if t_units <= 0.0 or shrink <= 0.0:
        return False

    # Fixture 2: Blind review queue conservation
    rev_l = ReviewLedger(flagged=2)
    rem, _, post_def, _ = ProcessBlindReviewQueue(6, 2, 5, 0.70, 0.0, 0.0, rev_l)
    if rem != 3 or rev_l.flagged != 8 or rev_l.completed != 5 or post_def <= 0.0:
        return False
    rev_l.unresolved = rem
    if rev_l.residual() != 0:
        return False

    # Fixture 3: Directed language-pair graph conservation
    req_l = RequestLedger()
    demands = np.full(NUM_LANG_PAIRS, 2, dtype=np.int32)
    backlog = np.zeros(NUM_LANG_PAIRS, dtype=np.int32)
    caps = np.full(NUM_LANG_PAIRS, 2.0, dtype=np.float64)
    comps = np.full(NUM_LANG_PAIRS, 0.75, dtype=np.float64)
    new_b, comp_now, _, _, _ = BuildDirectedLanguagePairGraph(
        demands, backlog, caps, comps, POLICIES[0], 0, 0.25, req_l
    )
    req_l.backlog_end = int(np.sum(new_b))
    if comp_now != 24 or req_l.residual() != 0:
        return False
    return True


def audit_metric_columns(results: list[ScenarioResult]) -> tuple[int, int, int]:
    """Return (non_finite, out_of_bounds, constant_columns) across all 9 metric columns."""
    if not results:
        return 0, 0, 9
    mat = np.array(
        [
            [
                r.first_pass_quality_rate,
                r.postreview_defect_rate,
                r.requests_completed_per_tick,
                r.request_wait_median_tick,
                r.request_wait_p95_tick,
                r.review_wait_p95_tick,
                r.training_units_per_100_requests,
                float(r.backlog_requests),
                r.pair_score_index,
            ]
            for r in results
        ],
        dtype=np.float64,
    )
    non_finite = int(np.sum(~np.isfinite(mat)))
    oob = int(np.sum((mat[:, :2] < -1e-9) | (mat[:, :2] > 1.0 + 1e-9)))
    spans = np.max(mat, axis=0) - np.min(mat, axis=0)
    const_cols = int(np.sum(spans <= 1e-12))
    return non_finite, oob, const_cols


def verify_all_scenario_bounds(results: list[ScenarioResult]) -> tuple[bool, int]:
    """Verify every ScenarioResult has finite metrics, zero residuals, and valid pair counts."""
    bad = 0
    for r in results:
        if r.request_residual != 0 or r.review_residual != 0:
            bad += 1
        if r.missing_pairs != 0 or r.self_pairs != 0:
            bad += 1
        if not (0.0 <= r.first_pass_quality_rate <= 1.0 and 0.0 <= r.postreview_defect_rate <= 1.0):
            bad += 1
        if r.requests_completed_per_tick < 0.0 or r.backlog_requests < 0:
            bad += 1
    return bad == 0, bad


def count_python_lines(project_dir: Path) -> tuple[int, int]:
    """Count (logical_lines, total_lines) across run.py, logos/*.py, and tests/test_selftest.py."""
    files = [project_dir / "run.py", project_dir / "tests" / "test_selftest.py"]
    files.extend(sorted((project_dir / "logos").glob("*.py")))
    logical = 0
    total = 0
    for f in files:
        if not f.is_file():
            continue
        for raw in f.read_text(encoding="utf-8").splitlines():
            total += 1
            s = raw.strip()
            if not s or s.startswith("#"):
                continue
            logical += 1
    return logical, total
