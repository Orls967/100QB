"""Self-test suite for day010j (Python)."""

from __future__ import annotations

from dataclasses import dataclass

from config import N_BASELINE, N_ECOS, N_ENTITIES, N_ROLES, ROLES, ROLE_PREDATOR, ROLE_PREY, STRATEGIES
from entities_registry import ENTITIES_10J
from fixtures import verify_all_bio_fixtures
from model import SimParams10j, run_biosecurity_sim
from rng import MASTER_SEED, Xoshiro256pp
from stats import fmt_fp4, jain_equity_fp
from svg import render_bar_svg, validate_svg_xml


@dataclass(frozen=True)
class SelftestOutcome10j:
    rng_ref_u64: int
    zero_intro_inv_fp: int
    chronic_b0_inv_fp: int
    chronic_b7_inv_fp: int
    budget_units_fp: int
    jain_bal_fp: int
    jain_skew_fp: int
    all_ok: bool


def run_selftest() -> SelftestOutcome10j:
    rng = Xoshiro256pp(MASTER_SEED)
    u1 = rng.next_u64()
    u2 = rng.next_u64()
    if u1 == 0 or u2 == 0 or u1 == u2:
        raise ValueError("rng degenerate")

    if len(ENTITIES_10J) != N_ENTITIES:
        raise ValueError(f"expected 192 entities, got {len(ENTITIES_10J)}")
    eco_counts = [0] * N_ECOS
    base_count = 0
    used_roles = 0
    for idx, ent in enumerate(ENTITIES_10J):
        if ent.id != idx or ent.home_eco >= N_ECOS or ent.role_id >= N_ROLES:
            raise ValueError(f"invalid entity {idx}")
        eco_counts[ent.home_eco] += 1
        used_roles |= 1 << ent.role_id
        if idx < N_BASELINE:
            if not ent.is_baseline_10i or ent.status != "native":
                raise ValueError(f"baseline entity {idx} altered")
            base_count += 1
    if base_count != 128 or used_roles != 0xFFFF or eco_counts != [48, 48, 48, 48]:
        raise ValueError("registry invariant failed")
    if ROLES[ROLE_PREY].code != "PREY" or not ROLES[ROLE_PREY].is_wator_baseline or ROLES[ROLE_PREDATOR].code != "PREDATOR" or not ROLES[ROLE_PREDATOR].is_wator_baseline:
        raise ValueError("wator baseline mismatch")

    r_zero = run_biosecurity_sim(SimParams10j.default_for(0, 0, 2, 2, 1, 0))
    if r_zero.total_invader_fp != 0 or r_zero.ecos_affected != 0 or r_zero.negative_states > 0:
        raise ValueError("zero intro control failed")

    r_b0 = run_biosecurity_sim(SimParams10j.default_for(7, 1, 3, 2, 1, 0))
    r_b7 = run_biosecurity_sim(SimParams10j.default_for(7, 1, 3, 2, 1, 7))
    if r_b7.total_invader_fp >= r_b0.total_invader_fp or r_b0.negative_states > 0 or r_b7.negative_states > 0:
        raise ValueError("integrated strategy failed to reduce invader biomass")

    for b in range(1, 8):
        if STRATEGIES[b].budget_cost_fp != 1_200_000:
            raise ValueError("budget mismatch")

    _, fix_err = verify_all_bio_fixtures()
    if fix_err != 0:
        raise ValueError("biosecurity fixtures err != 0")

    if fmt_fp4(-12345) != "-1.2345" or fmt_fp4(50) != "0.0050":
        raise ValueError("fmt_fp4 mismatch")
    svg = render_bar_svg("Test", "Sub", ["A", "B"], [5000, 8000], "u")
    if not validate_svg_xml(svg):
        raise ValueError("svg validation failed")

    j_bal = jain_equity_fp([10000, 10000, 10000, 10000])
    j_skew = jain_equity_fp([10000, 4000, 4000, 4000])
    if j_bal <= j_skew:
        raise ValueError("jain ordering failed")

    return SelftestOutcome10j(
        rng_ref_u64=u1,
        zero_intro_inv_fp=r_zero.total_invader_fp,
        chronic_b0_inv_fp=r_b0.total_invader_fp,
        chronic_b7_inv_fp=r_b7.total_invader_fp,
        budget_units_fp=1_200_000,
        jain_bal_fp=j_bal,
        jain_skew_fp=j_skew,
        all_ok=True,
    )
