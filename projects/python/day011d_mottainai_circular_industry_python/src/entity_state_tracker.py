"""Per-entity (544 entities) operational state tracker and inflow/outflow summary."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple
import numpy as np

from config import NUM_ENTITIES
from entities_registry import EntitySpec
from interactions import AllPairsTables


@dataclass(frozen=True)
class EntityActivitySummary:
    """Directed interaction activity and compatibility profile for one entity."""

    entity_id: str
    ent_idx: int
    ecosystem_code: str
    role_id: str
    op_state: str
    outbound_pairs: int
    inbound_pairs: int
    total_base_offer_kg: int
    mean_outbound_compat_bp: float
    mean_inbound_compat_bp: float


def compute_entity_activity_summaries(
    entities: Tuple[EntitySpec, ...],
    tables: AllPairsTables,
) -> Tuple[EntityActivitySummary, ...]:
    """Compute exact outbound/inbound counts and offer totals for all 544 entities."""
    out_cnt = np.bincount(tables.pair_from, minlength=NUM_ENTITIES)
    in_cnt = np.bincount(tables.pair_to, minlength=NUM_ENTITIES)
    out_offer = np.bincount(tables.pair_from, weights=tables.base_offer_kg, minlength=NUM_ENTITIES)
    out_compat = np.bincount(tables.pair_from, weights=tables.compat_bp, minlength=NUM_ENTITIES)
    in_compat = np.bincount(tables.pair_to, weights=tables.compat_bp, minlength=NUM_ENTITIES)

    summaries: List[EntityActivitySummary] = []
    for e in entities:
        oc = max(1, int(out_cnt[e.ent_idx]))
        ic = max(1, int(in_cnt[e.ent_idx]))
        summaries.append(
            EntityActivitySummary(
                entity_id=e.entity_id,
                ent_idx=e.ent_idx,
                ecosystem_code=e.ecosystem_code,
                role_id=e.role_id,
                op_state=e.op_state,
                outbound_pairs=int(out_cnt[e.ent_idx]),
                inbound_pairs=int(in_cnt[e.ent_idx]),
                total_base_offer_kg=int(out_offer[e.ent_idx]),
                mean_outbound_compat_bp=round(float(out_compat[e.ent_idx]) / oc, 2),
                mean_inbound_compat_bp=round(float(in_compat[e.ent_idx]) / ic, 2),
            )
        )
    assert len(summaries) == NUM_ENTITIES
    return tuple(summaries)


def audit_entity_symmetry(summaries: Tuple[EntityActivitySummary, ...]) -> Dict[str, object]:
    """Verify every entity has exactly 543 outbound and 543 inbound directed pairs."""
    bad = sum(1 for s in summaries if s.outbound_pairs != NUM_ENTITIES - 1 or s.inbound_pairs != NUM_ENTITIES - 1)
    return {
        "num_entities": len(summaries),
        "expected_degree": NUM_ENTITIES - 1,
        "degree_mismatches": bad,
        "all_543_degree": bad == 0,
    }
