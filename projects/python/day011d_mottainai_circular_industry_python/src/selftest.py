"""Self-test suite for day011d Mottainai Circular Industry Symbiosis."""

from __future__ import annotations

from dataclasses import dataclass

from config import EXPECTED_DIRECTED_PAIRS, MASTER_SEED, NUM_ECOSYSTEMS, NUM_ENTITIES, NUM_ROLES
from ecosystems import run_ecosystem_control_benchmarks
from entities_registry import audit_registry, build_entities_registry
from interactions import audit_pair_bitmap, build_all_pairs_tables, evaluate_scenario
from materials import verify_material_fixtures
from policies import audit_policy_table
from rng import DeterministicRNG
from roles_catalog import build_role_compat_matrix, build_roles_catalog


@dataclass(frozen=True)
class SelftestResult:
    all_ok: bool
    rng_ref_u64: int
    reg_entities: int
    reg_roles: int
    observed_pairs: int
    ref_recovery_ratio: float
    ref_residual_kg: int


def run_selftest() -> SelftestResult:
    """Run deterministic self-tests across RNG, registry, materials, ecosystems, and all-pairs."""
    rng = DeterministicRNG(MASTER_SEED)
    rng_ref = rng.next_u64()

    roles = build_roles_catalog()
    entities = build_entities_registry(roles)
    reg = audit_registry(entities, roles)
    assert reg["num_entities"] == NUM_ENTITIES
    assert reg["num_roles"] == NUM_ROLES
    assert reg["all_roles_ge_3"] is True
    assert reg["exact_34_per_eco"] is True

    mat = verify_material_fixtures()
    assert mat["all_balanced"] is True

    ecos = run_ecosystem_control_benchmarks()
    assert len(ecos) == NUM_ECOSYSTEMS
    assert len({round(e.primary_metric_val, 4) for e in ecos}) >= 10

    pol = audit_policy_table()
    assert pol["all_distinct"] is True

    compat = build_role_compat_matrix(roles)
    tables = build_all_pairs_tables(entities, roles, compat)
    bmp = audit_pair_bitmap(tables)
    assert bmp["expected_pairs"] == EXPECTED_DIRECTED_PAIRS
    assert bmp["observed_pairs"] == EXPECTED_DIRECTED_PAIRS
    assert bmp["missing_pairs"] == 0
    assert bmp["self_pairs"] == 0

    res0 = evaluate_scenario(tables, 0, 0, 2, 2, 1, 1, 0)
    res8 = evaluate_scenario(tables, 8, 0, 2, 2, 1, 1, 8)
    assert res0.balance_residual_kg == 0
    assert res8.balance_residual_kg == 0
    assert res8.recovery_ratio > res0.recovery_ratio

    return SelftestResult(
        all_ok=True,
        rng_ref_u64=rng_ref,
        reg_entities=NUM_ENTITIES,
        reg_roles=NUM_ROLES,
        observed_pairs=bmp["observed_pairs"],
        ref_recovery_ratio=res0.recovery_ratio,
        ref_residual_kg=res0.balance_residual_kg,
    )
