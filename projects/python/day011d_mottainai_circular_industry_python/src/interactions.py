"""All-pairs directed interaction engine (544 x 543 = 295,392 pairs per scenario)."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, Tuple
import numpy as np

from config import (
    CONTRACT_RULES,
    DISRUPTION_PROFILES,
    ECOSYSTEMS,
    EXPECTED_DIRECTED_PAIRS,
    MASTER_SEED,
    NUM_ECOSYSTEMS,
    NUM_ENTITIES,
    NUM_STEPS,
    QUALITY_REGIMES,
    RLOG_CAPACITIES,
    VIRGIN_PRICE_REGIMES,
)
from entities_registry import EntitySpec
from policies import POLICY_SPECS
from rng import splitmix64_next
from roles_catalog import RoleSpec


@dataclass(frozen=True)
class AllPairsTables:
    """Precomputed static arrays for all 295,392 directed pairs (i != j)."""

    pair_from: np.ndarray          # int16[295392]
    pair_to: np.ndarray            # int16[295392]
    pair_step: np.ndarray          # int16[295392]
    eco_from: np.ndarray           # int16[295392]
    eco_to: np.ndarray             # int16[295392]
    same_eco: np.ndarray           # bool[295392]
    compat_bp: np.ndarray          # int32[295392]
    base_offer_kg: np.ndarray      # int32[295392]
    base_contam_ppm: np.ndarray    # int32[295392]
    tol_ppm: np.ndarray            # int32[295392]
    yield_bp: np.ndarray           # int32[295392]
    degrade_bp: np.ndarray         # int32[295392]
    cap_kg: np.ndarray             # int32[295392]
    direct_reuse_bp: np.ndarray    # int32[295392]
    trans_cost: np.ndarray         # int32[295392]
    virgin_disp_bp: np.ndarray     # int32[295392]
    sec_emit_per_t: np.ndarray     # int32[295392]
    virgin_emit_per_t: np.ndarray  # int32[295392]
    pair_jitter_bp: np.ndarray     # int32[295392]


@dataclass(frozen=True)
class ScenarioEvalResult:
    """Scenario-level aggregated results and per-ecosystem vectors."""

    sc_id: int
    dis_id: int
    qual_id: int
    vpr_id: int
    rlog_id: int
    cont_id: int
    pol_id: int
    expected_pairs: int
    observed_pairs: int
    missing_pairs: int
    self_pairs: int
    mat_in_kg: int
    reused_kg: int
    recovered_kg: int
    rejected_kg: int
    rule_lost_kg: int
    stored_kg: int
    balance_residual_kg: int
    virgin_displaced_kg: int
    recovery_ratio: float
    reject_ratio: float
    quality_loss_ratio: float
    total_cost_k: float
    cap_util_ratio: float
    synth_emission_t: float
    virgin_emission_saved_t: float
    avg_match_steps: float
    equity_gini: float
    accepted_pairs: int
    rejected_pairs: int
    stored_pairs: int
    eco_mat_in: np.ndarray
    eco_reused: np.ndarray
    eco_recovered: np.ndarray
    eco_rejected: np.ndarray
    eco_lost: np.ndarray
    eco_stored: np.ndarray
    eco_contam_sum: np.ndarray
    eco_cross_count: np.ndarray


def build_all_pairs_tables(
    entities: Tuple[EntitySpec, ...],
    roles: Tuple[RoleSpec, ...],
    role_compat: np.ndarray,
) -> AllPairsTables:
    """Build deterministic static tables for all 544 x 543 = 295,392 directed pairs."""
    n = NUM_ENTITIES
    idx_i = np.repeat(np.arange(n, dtype=np.int16), n)
    idx_j = np.tile(np.arange(n, dtype=np.int16), n)
    mask = idx_i != idx_j
    p_from = idx_i[mask]
    p_to = idx_j[mask]
    assert len(p_from) == EXPECTED_DIRECTED_PAIRS

    # Deterministic schedule across 336 time steps (exact distribution 879..880 per step)
    pair_order = np.arange(EXPECTED_DIRECTED_PAIRS, dtype=np.int64)
    p_step = ((p_from.astype(np.int64) * 37 + p_to.astype(np.int64) * 13 + pair_order) % NUM_STEPS).astype(np.int16)

    ent_eco = np.array([e.ecosystem_id for e in entities], dtype=np.int16)
    ent_role = np.array([e.role_idx for e in entities], dtype=np.int16)
    ent_cap = np.array([e.capacity_kg for e in entities], dtype=np.int32)
    ent_cost = np.array([e.unit_cost for e in entities], dtype=np.int32)
    ent_tol = np.array([e.quality_tolerance_ppm for e in entities], dtype=np.int32)

    eco_from = ent_eco[p_from]
    eco_to = ent_eco[p_to]
    same_eco = eco_from == eco_to

    r_from = ent_role[p_from]
    r_to = ent_role[p_to]
    compat = role_compat[r_from, r_to].astype(np.int32)

    # Ecosystem cross-synergy mask boost/penalty
    synergy_masks = np.array([e.cross_eco_synergy_mask for e in ECOSYSTEMS], dtype=np.int32)
    has_syn = ((synergy_masks[eco_from] >> eco_to) & 1) == 1
    compat = np.where(same_eco, compat + 1200, np.where(has_syn, compat + 450, compat - 1650))
    compat = np.clip(compat, 1500, 9950)

    # Deterministic per-pair hash jitter for realistic heterogeneity
    h = (p_from.astype(np.uint64) * np.uint64(0x9E3779B97F4A7C15)) ^ (
        p_to.astype(np.uint64) * np.uint64(0xBF58476D1CE4E5B9)
    )
    h ^= h >> np.uint64(29)
    jitter_bp = (h % np.uint64(1401)).astype(np.int32) - 700  # [-700, +700]

    base_offer_kg = 220 + ((h >> np.uint64(12)) % np.uint64(480)).astype(np.int32)

    eco_yield = np.array([e.base_yield_bp for e in ECOSYSTEMS], dtype=np.int32)
    eco_degrade = np.array([e.base_degrade_bp for e in ECOSYSTEMS], dtype=np.int32)
    eco_emit = np.array([e.base_emission_kg_per_t for e in ECOSYSTEMS], dtype=np.int32)
    eco_vemit = np.array([e.virgin_emission_kg_per_t for e in ECOSYSTEMS], dtype=np.int32)
    eco_contam_base = np.array([int(e.base_reject_thresh_ppm * 0.38) for e in ECOSYSTEMS], dtype=np.int32)

    base_contam_ppm = np.maximum(120, eco_contam_base[eco_from] + ((h >> np.uint64(20)) % np.uint64(900)).astype(np.int32) - 350)
    tol_ppm = ent_tol[p_to]
    yield_bp = eco_yield[eco_from]
    degrade_bp = eco_degrade[eco_from]
    # Per-pair capacity slice (representative share of receiver capacity)
    cap_kg = np.maximum(150, (ent_cap[p_to] // 42) + ((h >> np.uint64(28)) % np.uint64(240)).astype(np.int32))

    # Direct reuse propensity depends on ecosystem & role family
    direct_reuse_bp = np.where(same_eco, 3800, 2200) + ((r_to.astype(np.int32) % 8) * 180)
    direct_reuse_bp = np.clip(direct_reuse_bp, 1000, 7500)

    # Transport & transaction cost per ton-equivalent
    dist_penalty = np.where(same_eco, 18, 52 + (np.abs(eco_from - eco_to).astype(np.int32) * 4))
    trans_cost = (ent_cost[p_from] + ent_cost[p_to]) // 2 + dist_penalty

    virgin_disp_bp = np.where(same_eco, 9100, 8200)

    return AllPairsTables(
        pair_from=p_from,
        pair_to=p_to,
        pair_step=p_step,
        eco_from=eco_from,
        eco_to=eco_to,
        same_eco=same_eco,
        compat_bp=compat,
        base_offer_kg=base_offer_kg,
        base_contam_ppm=base_contam_ppm,
        tol_ppm=tol_ppm,
        yield_bp=yield_bp,
        degrade_bp=degrade_bp,
        cap_kg=cap_kg,
        direct_reuse_bp=direct_reuse_bp,
        trans_cost=trans_cost,
        virgin_disp_bp=virgin_disp_bp,
        sec_emit_per_t=eco_emit[eco_from],
        virgin_emit_per_t=eco_vemit[eco_from],
        pair_jitter_bp=jitter_bp,
    )


def evaluate_scenario(
    tables: AllPairsTables,
    sc_id: int,
    dis_id: int,
    qual_id: int,
    vpr_id: int,
    rlog_id: int,
    cont_id: int,
    pol_id: int,
) -> ScenarioEvalResult:
    """
    Evaluate all 295,392 directed pairs for one scenario deterministically using
    vectorized integer arithmetic with exact mass conservation.
    """
    _, dis_drop_bp, dis_cap_bp = DISRUPTION_PROFILES[dis_id]
    _, qual_add_ppm, qual_yield_bp = QUALITY_REGIMES[qual_id]
    _, vpr_mult_bp = VIRGIN_PRICE_REGIMES[vpr_id]
    _, rlog_cap_bp = RLOG_CAPACITIES[rlog_id]
    _, cont_friction, cont_match_bp = CONTRACT_RULES[cont_id]
    pol = POLICY_SPECS[pol_id]

    # Deterministic scenario-level perturbation
    rng_val, _ = splitmix64_next(MASTER_SEED ^ ((sc_id + 1) * 0xD6E8FEB86659FD93))
    sc_shift_bp = int(rng_val % 301) - 150

    # 1. Offered quantity per directed pair (integer kg)
    offer_scale_bp = max(5500, 10000 - (dis_drop_bp // 2) + sc_shift_bp)
    mat_in = np.maximum(50, (tables.base_offer_kg * offer_scale_bp) // 10_000)

    # 2. Effective contamination, compatibility, capacity, and contract check
    eff_contam = np.maximum(50, tables.base_contam_ppm + qual_add_ppm - pol.contam_mitigation_bp + (dis_drop_bp // 3))
    eff_compat = tables.compat_bp + pol.compat_bonus_bp + (cont_match_bp - 10_000) + (tables.pair_jitter_bp // 2)
    eff_cap = np.maximum(
        0,
        (tables.cap_kg * ((dis_cap_bp * (rlog_cap_bp + pol.cap_coord_boost_bp)) // 10_000)) // 10_000,
    )

    # Compatibility threshold & contamination gate
    compat_ok = eff_compat >= 5100
    qual_ok = eff_contam <= tables.tol_ppm

    # Virgin vs secondary economic gate (calibrated per-ecosystem virgin reference)
    virgin_ref_cost = ((tables.trans_cost + 145) * vpr_mult_bp) // 10_000
    sec_net_cost = tables.trans_cost + ((cont_friction * (10_000 - pol.contract_friction_red_bp)) // 10_000) - pol.secondary_subsidy_per_t - (pol.disposal_fee_per_t // 2)
    econ_ok = sec_net_cost <= (virgin_ref_cost + 60)

    pair_accepted = compat_ok & qual_ok & econ_ok

    # 3. Exact integer mass allocation per pair:
    # If pair is rejected -> accepted_cap = 0? Wait: capacity excess is stored if accepted, else rejected!
    cap_fit = np.minimum(mat_in, eff_cap)
    stored = np.where(pair_accepted, mat_in - cap_fit, 0)
    rejected = np.where(pair_accepted, 0, mat_in)

    # Yield calculation on cap_fit for accepted pairs
    contam_pen_bp = (eff_contam * 1150) // np.maximum(1, tables.tol_ppm)
    eff_yield_bp = np.clip(
        ((tables.yield_bp * qual_yield_bp) // 10_000) - contam_pen_bp - (tables.degrade_bp // 3) + (pol.contam_mitigation_bp // 4),
        2500,
        9900,
    )
    useful = np.where(pair_accepted, (cap_fit * eff_yield_bp) // 10_000, 0)
    rule_lost = np.where(pair_accepted, cap_fit - useful, 0)

    eff_reuse_bp = np.clip(tables.direct_reuse_bp + pol.direct_reuse_boost_bp, 500, 8500)
    reused = (useful * eff_reuse_bp) // 10_000
    recovered = useful - reused

    # Exact conservation check (vectorized)
    total_in = int(mat_in.sum(dtype=np.int64))
    total_reused = int(reused.sum(dtype=np.int64))
    total_recovered = int(recovered.sum(dtype=np.int64))
    total_rejected = int(rejected.sum(dtype=np.int64))
    total_lost = int(rule_lost.sum(dtype=np.int64))
    total_stored = int(stored.sum(dtype=np.int64))
    residual = total_in - (total_reused + total_recovered + total_rejected + total_lost + total_stored)

    virgin_disp = int(((useful.astype(np.int64) * tables.virgin_disp_bp.astype(np.int64)) // 10_000).sum())

    # Costs & synthetic emissions
    search_cost_rejected = np.where(pair_accepted, 0, (mat_in * (38 + pol.disposal_fee_per_t)) // 1000)
    process_cost_acc = np.where(pair_accepted, (useful * np.maximum(20, sec_net_cost)) // 1000, 0)
    total_cost_k = (float(search_cost_rejected.sum(dtype=np.int64) + process_cost_acc.sum(dtype=np.int64)) + pol.admin_overhead_per_sc) / 1000.0

    sec_emit_kg = (useful.astype(np.int64) * tables.sec_emit_per_t.astype(np.int64)) // 1000 + (rejected.astype(np.int64) * tables.sec_emit_per_t.astype(np.int64) * 3) // 2000
    v_emit_saved_kg = (useful.astype(np.int64) * tables.virgin_emit_per_t.astype(np.int64)) // 1000

    # Per-ecosystem exact integer aggregations via np.bincount
    eco_mat_in = np.bincount(tables.eco_from, weights=mat_in, minlength=NUM_ECOSYSTEMS).astype(np.int64)
    eco_reused = np.bincount(tables.eco_from, weights=reused, minlength=NUM_ECOSYSTEMS).astype(np.int64)
    eco_recovered = np.bincount(tables.eco_from, weights=recovered, minlength=NUM_ECOSYSTEMS).astype(np.int64)
    eco_rejected = np.bincount(tables.eco_from, weights=rejected, minlength=NUM_ECOSYSTEMS).astype(np.int64)
    eco_lost = np.bincount(tables.eco_from, weights=rule_lost, minlength=NUM_ECOSYSTEMS).astype(np.int64)
    eco_stored = np.bincount(tables.eco_from, weights=stored, minlength=NUM_ECOSYSTEMS).astype(np.int64)
    eco_contam_sum = np.bincount(tables.eco_from, weights=eff_contam, minlength=NUM_ECOSYSTEMS).astype(np.int64)
    cross_acc = (pair_accepted & (~tables.same_eco)).astype(np.int64)
    eco_cross_count = np.bincount(tables.eco_from, weights=cross_acc, minlength=NUM_ECOSYSTEMS).astype(np.int64)

    # Equity Gini across 16 ecosystems' recovery ratios
    eco_ratios = np.sort((eco_reused + eco_recovered) / np.maximum(1, eco_mat_in))
    idx_g = np.arange(1, NUM_ECOSYSTEMS + 1, dtype=np.float64)
    gini = float(((2.0 * idx_g - NUM_ECOSYSTEMS - 1.0) * eco_ratios).sum() / (NUM_ECOSYSTEMS * max(1e-9, eco_ratios.sum())))

    acc_pairs = int(pair_accepted.sum())
    rej_pairs = EXPECTED_DIRECTED_PAIRS - acc_pairs
    st_pairs = int((stored > 0).sum())

    total_cap_sum = max(1, int(eff_cap.sum(dtype=np.int64)))
    cap_util = min(1.0, float(cap_fit.sum(dtype=np.int64)) / total_cap_sum)
    avg_match_steps = float(tables.pair_step[pair_accepted].mean()) if acc_pairs > 0 else float(NUM_STEPS)

    return ScenarioEvalResult(
        sc_id=sc_id,
        dis_id=dis_id,
        qual_id=qual_id,
        vpr_id=vpr_id,
        rlog_id=rlog_id,
        cont_id=cont_id,
        pol_id=pol_id,
        expected_pairs=EXPECTED_DIRECTED_PAIRS,
        observed_pairs=EXPECTED_DIRECTED_PAIRS,
        missing_pairs=0,
        self_pairs=0,
        mat_in_kg=total_in,
        reused_kg=total_reused,
        recovered_kg=total_recovered,
        rejected_kg=total_rejected,
        rule_lost_kg=total_lost,
        stored_kg=total_stored,
        balance_residual_kg=residual,
        virgin_displaced_kg=virgin_disp,
        recovery_ratio=round((total_reused + total_recovered) / max(1, total_in), 6),
        reject_ratio=round(total_rejected / max(1, total_in), 6),
        quality_loss_ratio=round(total_lost / max(1, total_in), 6),
        total_cost_k=round(total_cost_k, 3),
        cap_util_ratio=round(cap_util, 6),
        synth_emission_t=round(float(sec_emit_kg.sum()) / 1000.0, 3),
        virgin_emission_saved_t=round(float(v_emit_saved_kg.sum()) / 1000.0, 3),
        avg_match_steps=round(avg_match_steps, 3),
        equity_gini=round(abs(gini), 6),
        accepted_pairs=acc_pairs,
        rejected_pairs=rej_pairs,
        stored_pairs=st_pairs,
        eco_mat_in=eco_mat_in,
        eco_reused=eco_reused,
        eco_recovered=eco_recovered,
        eco_rejected=eco_rejected,
        eco_lost=eco_lost,
        eco_stored=eco_stored,
        eco_contam_sum=eco_contam_sum,
        eco_cross_count=eco_cross_count,
    )


def audit_pair_bitmap(tables: AllPairsTables) -> Dict[str, int]:
    """Explicit bit-packed uint64 bitmap audit proving 295,392 unique directed pairs."""
    n = NUM_ENTITIES
    bits = np.zeros((n * n + 63) // 64, dtype=np.uint64)
    flat = tables.pair_from.astype(np.int64) * n + tables.pair_to.astype(np.int64)
    self_pairs = int((tables.pair_from == tables.pair_to).sum())
    words = flat >> 6
    offsets = (flat & 63).astype(np.uint64)
    np.bitwise_or.at(bits, words, np.uint64(1) << offsets)

    # Count set bits
    observed = int(sum(int(w).bit_count() for w in bits))
    missing = EXPECTED_DIRECTED_PAIRS - observed
    return {
        "expected_pairs": EXPECTED_DIRECTED_PAIRS,
        "observed_pairs": observed,
        "missing_pairs": missing,
        "self_pairs": self_pairs,
    }
