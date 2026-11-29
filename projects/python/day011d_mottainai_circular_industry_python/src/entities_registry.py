"""Registry of 544 entities (34 per ecosystem, all 176 roles >= 3x) and 544x544 matrices."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple
import numpy as np

from config import (
    ECOSYSTEMS,
    ENTITIES_PER_ECOSYSTEM,
    MASTER_SEED,
    MIN_ENTITIES_PER_ROLE,
    NUM_ECOSYSTEMS,
    NUM_ENTITIES,
    NUM_ROLES,
)
from rng import DeterministicRNG, entity_seed
from roles_catalog import RoleSpec


@dataclass(frozen=True)
class EntitySpec:
    """Static + initial operational specification of one entity."""

    entity_id: str
    ent_idx: int
    role_idx: int
    role_id: str
    ecosystem_id: int
    ecosystem_code: str
    local_jobdesk: str
    capacity_kg: int
    unit_cost: int
    quality_tolerance_ppm: int
    initial_stock_kg: int
    op_state: str  # READY, BUFFERED, HIGH_UTIL, AUDIT_WATCH


def build_entities_registry(roles: Tuple[RoleSpec, ...]) -> Tuple[EntitySpec, ...]:
    """Create exactly 544 entities: 34 per ecosystem, all 176 roles used >= 3 times."""
    entities: List[EntitySpec] = []
    op_states = ("READY", "BUFFERED", "HIGH_UTIL", "AUDIT_WATCH")

    for ent_idx in range(NUM_ENTITIES):
        eco_id = ent_idx // ENTITIES_PER_ECOSYSTEM
        local_idx = ent_idx % ENTITIES_PER_ECOSYSTEM
        # Stride coprime-ish assignment so every role appears 3 or 4 times across ecosystems
        role_idx = (ent_idx * 37 + eco_id * 11) % NUM_ROLES if False else (ent_idx % NUM_ROLES)
        # Verify: ent_idx % 176 distributes 0..175 evenly: 0..15 appear 4x, 16..175 appear 3x -> 64+480=544
        role = roles[role_idx]
        eco = ECOSYSTEMS[eco_id]

        rng = DeterministicRNG(entity_seed(MASTER_SEED, ent_idx))
        cap_kg = (eco.capacity_base_t * 1000) // ENTITIES_PER_ECOSYSTEM + rng.next_int(-4500, 8500)
        cap_kg = max(12_000, cap_kg)
        unit_cost = eco.base_process_cost_per_t + rng.next_int(-18, 28) + role.capacity_tier * 4
        qual_tol = eco.base_reject_thresh_ppm + rng.next_int(-350, 450)
        qual_tol = max(600, qual_tol)
        init_stock = rng.next_int(1500, 6500)
        op_state = op_states[(ent_idx + role.family_idx) % len(op_states)]

        local_jobdesk = (
            f"ENT_{ent_idx:03d}@{eco.name}: {role.role_name} "
            f"(slot {local_idx + 1}/34, target {eco.primary_metric})"
        )
        entities.append(
            EntitySpec(
                entity_id=f"ENT_{ent_idx:03d}",
                ent_idx=ent_idx,
                role_idx=role_idx,
                role_id=role.role_id,
                ecosystem_id=eco_id,
                ecosystem_code=eco.code,
                local_jobdesk=local_jobdesk,
                capacity_kg=cap_kg,
                unit_cost=unit_cost,
                quality_tolerance_ppm=qual_tol,
                initial_stock_kg=init_stock,
                op_state=op_state,
            )
        )

    assert len(entities) == NUM_ENTITIES
    return tuple(entities)


def audit_registry(entities: Tuple[EntitySpec, ...], roles: Tuple[RoleSpec, ...]) -> Dict[str, object]:
    """Verify all registry invariants (counts, role coverage >=3, 34 per ecosystem)."""
    role_counts = [0] * NUM_ROLES
    eco_counts = [0] * NUM_ECOSYSTEMS
    seen_ids = set()

    for e in entities:
        seen_ids.add(e.entity_id)
        role_counts[e.role_idx] += 1
        eco_counts[e.ecosystem_id] += 1

    min_role = min(role_counts)
    max_role = max(role_counts)
    unused_roles = sum(1 for c in role_counts if c == 0)
    unique_jobdesks = len({r.jobdesk for r in roles})

    return {
        "num_entities": len(entities),
        "unique_entity_ids": len(seen_ids),
        "num_roles": len(roles),
        "unique_role_jobdesks": unique_jobdesks,
        "unused_roles": unused_roles,
        "min_entities_per_role": min_role,
        "max_entities_per_role": max_role,
        "eco_counts_min": min(eco_counts),
        "eco_counts_max": max(eco_counts),
        "all_roles_ge_3": min_role >= MIN_ENTITIES_PER_ROLE,
        "exact_34_per_eco": min(eco_counts) == ENTITIES_PER_ECOSYSTEM and max(eco_counts) == ENTITIES_PER_ECOSYSTEM,
    }


def build_entity_vectors(entities: Tuple[EntitySpec, ...]) -> Dict[str, np.ndarray]:
    """Pack entity attributes into contiguous NumPy arrays for vectorized simulation."""
    return {
        "eco_id": np.array([e.ecosystem_id for e in entities], dtype=np.int16),
        "role_idx": np.array([e.role_idx for e in entities], dtype=np.int16),
        "capacity_kg": np.array([e.capacity_kg for e in entities], dtype=np.int32),
        "unit_cost": np.array([e.unit_cost for e in entities], dtype=np.int32),
        "qual_tol_ppm": np.array([e.quality_tolerance_ppm for e in entities], dtype=np.int32),
        "init_stock_kg": np.array([e.initial_stock_kg for e in entities], dtype=np.int32),
    }
