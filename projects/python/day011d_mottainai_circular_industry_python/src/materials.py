"""Material categories, contamination/quality degradation, and exact integer mass balance."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, Tuple

from config import BALANCE_TOLERANCE, ECOSYSTEMS, NUM_ECOSYSTEMS


@dataclass(frozen=True)
class MaterialFlowLedger:
    """Exact integer-kg material conservation ledger."""

    material_in_kg: int
    reused_kg: int
    recovered_kg: int
    rejected_kg: int
    rule_lost_kg: int
    stored_kg: int

    @property
    def accounted_out_kg(self) -> int:
        return self.reused_kg + self.recovered_kg + self.rejected_kg + self.rule_lost_kg + self.stored_kg

    @property
    def residual_kg(self) -> int:
        return self.material_in_kg - self.accounted_out_kg

    @property
    def relative_residual(self) -> float:
        if self.material_in_kg <= 0:
            return 0.0
        return abs(self.residual_kg) / float(self.material_in_kg)

    def is_balanced(self) -> bool:
        return (
            self.residual_kg == 0
            and self.relative_residual <= BALANCE_TOLERANCE
            and self.reused_kg >= 0
            and self.recovered_kg >= 0
            and self.rejected_kg >= 0
            and self.rule_lost_kg >= 0
            and self.stored_kg >= 0
        )


def evaluate_lot_conversion(
    offered_kg: int,
    contam_ppm: int,
    tol_ppm: int,
    yield_bp: int,
    degrade_bp: int,
    avail_cap_kg: int,
    direct_reuse_bp: int,
) -> MaterialFlowLedger:
    """
    Evaluate a single secondary-material lot deterministically with exact integer conservation:
    material_in = reused + recovered + rejected + rule_lost + stored.
    """
    if offered_kg <= 0:
        return MaterialFlowLedger(0, 0, 0, 0, 0, 0)

    # Zero-capacity control: everything exceeding available capacity is stored in buffer
    if avail_cap_kg <= 0:
        return MaterialFlowLedger(
            material_in_kg=offered_kg,
            reused_kg=0,
            recovered_kg=0,
            rejected_kg=0,
            rule_lost_kg=0,
            stored_kg=offered_kg,
        )

    accepted_cap = min(offered_kg, avail_cap_kg)
    stored_kg = offered_kg - accepted_cap

    # Contamination gate: if contamination exceeds tolerance, lot is rejected
    if contam_ppm > tol_ppm:
        return MaterialFlowLedger(
            material_in_kg=offered_kg,
            reused_kg=0,
            recovered_kg=0,
            rejected_kg=accepted_cap,
            rule_lost_kg=0,
            stored_kg=stored_kg,
        )

    # Effective yield adjusted by contamination ratio and degradation
    contam_penalty_bp = (contam_ppm * 1200) // max(1, tol_ppm)
    eff_yield_bp = max(2500, min(9950, yield_bp - contam_penalty_bp - (degrade_bp // 3)))
    total_useful = (accepted_cap * eff_yield_bp) // 10_000
    rule_lost_kg = accepted_cap - total_useful

    reused_kg = (total_useful * max(0, min(10_000, direct_reuse_bp))) // 10_000
    recovered_kg = total_useful - reused_kg

    return MaterialFlowLedger(
        material_in_kg=offered_kg,
        reused_kg=reused_kg,
        recovered_kg=recovered_kg,
        rejected_kg=0,
        rule_lost_kg=rule_lost_kg,
        stored_kg=stored_kg,
    )


def verify_material_fixtures() -> Dict[str, object]:
    """Run hand-calculated conversion, zero-contamination, and zero-capacity controls."""
    # Fixture 1: Clean lot (0 ppm contamination), plenty of capacity
    f_clean = evaluate_lot_conversion(
        offered_kg=10_000,
        contam_ppm=0,
        tol_ppm=4000,
        yield_bp=9000,
        degrade_bp=300,
        avail_cap_kg=20_000,
        direct_reuse_bp=4000,
    )
    # eff_yield_bp = 9000 - 0 - 100 = 8900 -> total_useful = 8900, rule_lost = 1100
    # reused = 8900 * 4000 // 10000 = 3560, recovered = 5340
    assert f_clean.is_balanced()
    assert f_clean.reused_kg == 3560
    assert f_clean.recovered_kg == 5340
    assert f_clean.rule_lost_kg == 1100

    # Fixture 2: Zero-capacity control
    f_zerocap = evaluate_lot_conversion(10_000, 500, 4000, 9000, 300, 0, 4000)
    assert f_zerocap.is_balanced()
    assert f_zerocap.stored_kg == 10_000 and f_zerocap.recovered_kg == 0

    # Fixture 3: Over-contaminated rejection control
    f_reject = evaluate_lot_conversion(10_000, 4500, 4000, 9000, 300, 10_000, 4000)
    assert f_reject.is_balanced()
    assert f_reject.rejected_kg == 10_000 and f_reject.recovered_kg == 0

    return {
        "clean_reused": f_clean.reused_kg,
        "clean_recovered": f_clean.recovered_kg,
        "clean_lost": f_clean.rule_lost_kg,
        "zerocap_stored": f_zerocap.stored_kg,
        "reject_rejected": f_reject.rejected_kg,
        "all_balanced": f_clean.is_balanced() and f_zerocap.is_balanced() and f_reject.is_balanced(),
    }


def material_category_table() -> Tuple[Dict[str, object], ...]:
    """Return metadata table for the 16 ecosystem material categories."""
    rows = []
    for eco in ECOSYSTEMS:
        rows.append({
            "eco_id": eco.eco_id,
            "ecosystem": eco.name,
            "material_category": eco.material_category,
            "base_yield_bp": eco.base_yield_bp,
            "base_degrade_bp": eco.base_degrade_bp,
            "reject_thresh_ppm": eco.base_reject_thresh_ppm,
            "virgin_emission_kg_per_t": eco.virgin_emission_kg_per_t,
            "secondary_emission_kg_per_t": eco.base_emission_kg_per_t,
        })
    assert len(rows) == NUM_ECOSYSTEMS
    return tuple(rows)
