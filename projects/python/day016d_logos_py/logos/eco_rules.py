"""Ecosystem-specific operating rules, demand/review dynamics, and fixtures for E00-E29."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .registry import ECOSYSTEM_NAMES, NUM_ECOSYSTEMS, Registry


@dataclass(frozen=True)
class EcoRuleSpec:
    eco_id: int
    name: str
    is_core_s10: bool
    demand_family: str
    urgency_weight: float
    review_sensitivity: float
    training_affinity: float
    rare_pair_focus: float
    batch_affinity: float
    glossary_dependency: float
    target_completion_ratio: float
    target_first_pass_q: float


def build_ecosystem_rules() -> list[EcoRuleSpec]:
    """Construct distinct synthetic operating rule specs for all 30 ecosystems (E00-E29)."""
    demand_families = ("balanced_multilang", "zipf_pareto_tail", "deterministic_burst")
    specs: list[EcoRuleSpec] = []
    for e_id, name in enumerate(ECOSYSTEM_NAMES):
        is_core = e_id < 4
        dfam = demand_families[e_id % 3]
        urgency = 1.0 + 0.08 * (e_id % 6) + (0.15 if e_id in (0, 1) else 0.0)
        rev_sens = 0.85 + 0.06 * ((e_id * 3) % 7) + (0.20 if e_id in (0, 1, 8, 9) else 0.0)
        trn_aff = 0.80 + 0.07 * ((e_id * 5) % 6) + (0.25 if e_id in (5, 6, 23) else 0.0)
        rare_foc = 0.15 + 0.05 * ((e_id * 2) % 8) + (0.20 if e_id == 10 else 0.0)
        batch_aff = 0.60 + 0.08 * ((e_id * 4) % 5) + (0.25 if e_id in (3, 14, 21) else 0.0)
        gloss_dep = 0.25 + 0.06 * ((e_id * 7) % 6) + (0.30 if e_id in (7, 19) else 0.0)
        tgt_comp = min(0.95, 0.68 + 0.008 * e_id)
        tgt_fpq = min(0.96, 0.72 + 0.006 * ((e_id * 3) % 10))
        specs.append(
            EcoRuleSpec(
                eco_id=e_id,
                name=name,
                is_core_s10=is_core,
                demand_family=dfam,
                urgency_weight=round(urgency, 4),
                review_sensitivity=round(rev_sens, 4),
                training_affinity=round(trn_aff, 4),
                rare_pair_focus=round(rare_foc, 4),
                batch_affinity=round(batch_aff, 4),
                glossary_dependency=round(gloss_dep, 4),
                target_completion_ratio=round(tgt_comp, 4),
                target_first_pass_q=round(tgt_fpq, 4),
            )
        )
    return specs


def evaluate_ecosystem_rule_adjustment(
    spec: EcoRuleSpec,
    base_fpq: float,
    base_review_load: int,
    doc_complexity: float,
    is_training_active: bool,
) -> tuple[float, int]:
    """Apply ecosystem-specific rule adjustment to quality and review load."""
    adj_fpq = base_fpq
    if is_training_active:
        adj_fpq += 0.015 * (spec.training_affinity - 0.80)
    adj_fpq -= 0.025 * doc_complexity * (spec.review_sensitivity - 0.85)
    adj_fpq = max(0.05, min(0.99, adj_fpq))

    extra_rev = int(round(base_review_load * 0.08 * (spec.review_sensitivity - 0.85)))
    adj_rev = max(0, base_review_load + extra_rev)
    return adj_fpq, adj_rev


def verify_ecosystem_rules_fixtures(reg: Registry) -> bool:
    """Verify all 30 ecosystem rule specs match registry and satisfy synthetic bounds."""
    specs = build_ecosystem_rules()
    if len(specs) != NUM_ECOSYSTEMS:
        return False
    seen_names: set[str] = set()
    for e_id, spec in enumerate(specs):
        if spec.eco_id != e_id or spec.name != reg.ecosystems[e_id].name:
            return False
        if spec.name in seen_names:
            return False
        seen_names.add(spec.name)
        if e_id < 4 and not spec.is_core_s10:
            return False
        if e_id >= 4 and spec.is_core_s10:
            return False
        if not (0.5 <= spec.urgency_weight <= 2.5):
            return False
        if not (0.5 <= spec.review_sensitivity <= 2.5):
            return False
        adj_q, adj_r = evaluate_ecosystem_rule_adjustment(spec, 0.78, 10, 0.35, True)
        if not (math.isfinite(adj_q) and 0.05 <= adj_q <= 0.99 and adj_r >= 0):
            return False
    return True


def summarize_ecosystem_diversity(benchmarks: list[dict]) -> dict[str, float | int]:
    """Compute cross-ecosystem dispersion metrics from control benchmarks."""
    if not benchmarks:
        return {"distinct_count": 0, "comp_span": 0.0, "fpq_span": 0.0, "backlog_span": 0}
    comps = np.array([float(b["completed_per_tick"]) for b in benchmarks], dtype=np.float64)
    fpqs = np.array([float(b["first_pass_q"]) for b in benchmarks], dtype=np.float64)
    backs = np.array([int(b["backlog_end"]) for b in benchmarks], dtype=np.int64)
    distinct = len({(b["completed_per_tick"], b["first_pass_q"], b["backlog_end"]) for b in benchmarks})
    return {
        "distinct_count": distinct,
        "comp_span": float(np.max(comps) - np.min(comps)),
        "fpq_span": float(np.max(fpqs) - np.min(fpqs)),
        "backlog_span": int(np.max(backs) - np.min(backs)),
    }
