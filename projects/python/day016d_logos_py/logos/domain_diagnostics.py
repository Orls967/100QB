"""Domain invariant diagnostics for Logos competency, review queue, and factorial grid."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .capability import TRAINING_REGIMES, UpdateSaturatingCompetency
from .model import CAPACITY_LEVELS, DEMAND_PATTERNS, DISRUPTIONS, MATCHING_RULES, POLICIES
from .quality_queue import ProcessBlindReviewQueue, ReviewLedger
from .registry import NUM_LANG_PAIRS, Registry
from .scenarios import ScenarioResult


@dataclass
class GridAuditReport:
    disruptions_ok: bool
    training_ok: bool
    demands_ok: bool
    capacities_ok: bool
    rules_ok: bool
    policies_ok: bool
    competency_concave_ok: bool
    review_monotonic_ok: bool
    errors: list[str]

    def all_ok(self) -> bool:
        return (
            self.disruptions_ok
            and self.training_ok
            and self.demands_ok
            and self.capacities_ok
            and self.rules_ok
            and self.policies_ok
            and self.competency_concave_ok
            and self.review_monotonic_ok
            and len(self.errors) == 0
        )


def verify_disruption_profiles() -> tuple[bool, list[str]]:
    errs: list[str] = []
    if len(DISRUPTIONS) != 10:
        errs.append(f"expected 10 disruptions, got {len(DISRUPTIONS)}")
        return False, errs
    seen: set[str] = set()
    for idx, d in enumerate(DISRUPTIONS):
        if d.dis_id != idx:
            errs.append(f"disruption {d.code} id mismatch {d.dis_id} != {idx}")
        if d.code in seen:
            errs.append(f"duplicate disruption code {d.code}")
        seen.add(d.code)
        if d.amplitude <= 0.0:
            errs.append(f"disruption {d.code} non-positive amplitude {d.amplitude}")
        if d.duration < 0 or d.start_step < 0:
            errs.append(f"disruption {d.code} negative timing")
        if d.rev_cap_mult <= 0.0 or d.train_win_mult <= 0.0 or d.svc_cap_mult <= 0.0:
            errs.append(f"disruption {d.code} non-positive multiplier")
        if d.complexity_ramp < 0.0 or d.routing_delay < 0.0:
            errs.append(f"disruption {d.code} negative penalty")
    return len(errs) == 0, errs


def verify_training_regimes() -> tuple[bool, list[str]]:
    errs: list[str] = []
    if len(TRAINING_REGIMES) != 6:
        errs.append(f"expected 6 training regimes, got {len(TRAINING_REGIMES)}")
        return False, errs
    prev_eff = -1.0
    for idx, tr in enumerate(TRAINING_REGIMES):
        if tr.regime_id != idx:
            errs.append(f"regime {tr.code} id mismatch")
        if tr.effort < prev_eff:
            errs.append(f"regime {tr.code} effort not monotonic")
        prev_eff = tr.effort
        if tr.eta <= 0.0 or tr.cap_penalty < 0.0 or tr.rare_target_mult < 1.0:
            errs.append(f"regime {tr.code} invalid bounds")
    return len(errs) == 0, errs


def verify_demand_cap_rule_levels() -> tuple[bool, list[str]]:
    errs: list[str] = []
    if len(DEMAND_PATTERNS) != 3:
        errs.append("expected 3 demand patterns")
    if len(CAPACITY_LEVELS) != 2 or CAPACITY_LEVELS[0] >= CAPACITY_LEVELS[1]:
        errs.append("invalid capacity levels")
    if len(MATCHING_RULES) != 3:
        errs.append("expected 3 matching rules")
    return len(errs) == 0, errs


def verify_policies_config() -> tuple[bool, list[str]]:
    errs: list[str] = []
    if len(POLICIES) != 9:
        errs.append(f"expected 9 policies, got {len(POLICIES)}")
        return False, errs
    seen: set[str] = set()
    for idx, p in enumerate(POLICIES):
        if p.pol_id != idx:
            errs.append(f"policy {p.code} id mismatch")
        if p.code in seen:
            errs.append(f"duplicate policy {p.code}")
        seen.add(p.code)
        if p.batch_throughput_mult <= 0.0 or p.shared_cap_ceiling <= 0.0:
            errs.append(f"policy {p.code} invalid multiplier")
    return len(errs) == 0, errs


def verify_competency_concavity() -> bool:
    """Verify saturating competency gain is strictly larger for lower initial competency."""
    low = np.array([0.20, 0.50, 0.85], dtype=np.float64)
    rare = np.array([True, True, True], dtype=bool)
    upd, _, _ = UpdateSaturatingCompetency(
        low, effort=0.25, eta=0.15, cap_penalty=0.15, rare_mask=rare, rare_boost=1.0, training_window_mult=1.0, decay_rate=0.0
    )
    gains = upd - low
    return bool(gains[0] > gains[1] > gains[2] > 0.0)


def verify_review_queue_monotonicity() -> bool:
    """Verify higher blind review capacity lowers postreview defect rate and queue wait."""
    l_tight = ReviewLedger()
    _, _, def_tight, wait_tight = ProcessBlindReviewQueue(12, 4, 4, 0.72, 0.10, 0.0, l_tight)
    l_loose = ReviewLedger()
    _, _, def_loose, wait_loose = ProcessBlindReviewQueue(12, 4, 12, 0.72, 0.10, 0.0, l_loose)
    return def_loose <= def_tight and wait_loose <= wait_tight


def run_full_grid_diagnostics(reg: Registry) -> GridAuditReport:
    """Execute all domain invariant checks across grid factors and core mechanisms."""
    d_ok, d_err = verify_disruption_profiles()
    t_ok, t_err = verify_training_regimes()
    m_ok, m_err = verify_demand_cap_rule_levels()
    p_ok, p_err = verify_policies_config()
    c_ok = verify_competency_concavity()
    r_ok = verify_review_queue_monotonicity()
    errs = d_err + t_err + m_err + p_err
    if reg.ent_lang_pair.min() < 0 or reg.ent_lang_pair.max() >= NUM_LANG_PAIRS:
        errs.append("entity language pair out of range")
    return GridAuditReport(
        disruptions_ok=d_ok,
        training_ok=t_ok,
        demands_ok=m_ok,
        capacities_ok=m_ok,
        rules_ok=m_ok,
        policies_ok=p_ok,
        competency_concave_ok=c_ok,
        review_monotonic_ok=r_ok,
        errors=errs,
    )


def summarize_scenario_distributions(results: list[ScenarioResult]) -> dict[str, dict[str, float]]:
    """Summarize min, median, mean, and max across key simulation metrics."""
    if not results:
        return {}
    fields = (
        "first_pass_quality_rate",
        "postreview_defect_rate",
        "requests_completed_per_tick",
        "request_wait_median_tick",
        "request_wait_p95_tick",
        "review_wait_p95_tick",
        "training_units_per_100_requests",
        "pair_score_index",
    )
    summary: dict[str, dict[str, float]] = {}
    for fld in fields:
        vals = np.array([float(getattr(r, fld)) for r in results], dtype=np.float64)
        summary[fld] = {
            "min": float(np.min(vals)),
            "median": float(np.median(vals)),
            "mean": float(math.fsum(vals.tolist()) / len(vals)),
            "max": float(np.max(vals)),
        }
    return summary
