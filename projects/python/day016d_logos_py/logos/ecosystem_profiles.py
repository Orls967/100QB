"""Detailed ecosystem profile verification and benchmark comparison for E00-E29."""

from __future__ import annotations

from dataclasses import dataclass
import math
import numpy as np

from .eco_rules import EcoRuleSpec, build_ecosystem_rules, evaluate_ecosystem_rule_adjustment
from .registry import ENTITIES_PER_ECO, NUM_ECOSYSTEMS, Registry


@dataclass
class EcoProfileAudit:
    eco_id: int
    name: str
    entity_count: int
    reviewer_count: int
    translator_count: int
    distinct_roles: int
    mean_beta_a: float
    mean_beta_b: float
    rule_adj_quality: float
    rule_adj_review_load: int
    benchmark_gap: float


def audit_all_ecosystem_profiles(reg: Registry, benchmarks: list[dict]) -> list[EcoProfileAudit]:
    """Audit entity composition, reviewer/translator split, and benchmark gap per ecosystem."""
    rules: list[EcoRuleSpec] = build_ecosystem_rules()
    audits: list[EcoProfileAudit] = []
    for e_id in range(NUM_ECOSYSTEMS):
        mask = reg.ent_eco_id == e_id
        ent_count = int(np.count_nonzero(mask))
        rev_count = int(np.count_nonzero(reg.ent_is_reviewer[mask] == 1))
        trn_count = ent_count - rev_count
        distinct_roles = len(set(reg.ent_role_id[mask].tolist()))
        mean_a = float(np.mean(reg.ent_beta_a[mask]))
        mean_b = float(np.mean(reg.ent_beta_b[mask]))
        adj_q, adj_r = evaluate_ecosystem_rule_adjustment(rules[e_id], 0.80, 14, reg.ecosystems[e_id].doc_complexity_mean, True)
        b_fpq = float(benchmarks[e_id]["first_pass_q"]) if e_id < len(benchmarks) else 0.0
        gap = b_fpq - reg.ecosystems[e_id].benchmark_target
        audits.append(
            EcoProfileAudit(
                eco_id=e_id,
                name=reg.ecosystems[e_id].name,
                entity_count=ent_count,
                reviewer_count=rev_count,
                translator_count=trn_count,
                distinct_roles=distinct_roles,
                mean_beta_a=round(mean_a, 4),
                mean_beta_b=round(mean_b, 4),
                rule_adj_quality=round(adj_q, 4),
                rule_adj_review_load=adj_r,
                benchmark_gap=round(gap, 4),
            )
        )
    return audits


def check_ecosystem_profile_invariants(audits: list[EcoProfileAudit]) -> bool:
    """Ensure every ecosystem has 34 entities, both translators & reviewers, and finite gaps."""
    if len(audits) != NUM_ECOSYSTEMS:
        return False
    for a in audits:
        if a.entity_count != ENTITIES_PER_ECO:
            return False
        if a.reviewer_count <= 0 or a.translator_count <= 0:
            return False
        if a.distinct_roles < 10:
            return False
        if not math.isfinite(a.benchmark_gap):
            return False
    return True
