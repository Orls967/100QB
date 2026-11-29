"""Material specification and quality-regime matrix (16 materials x 9 quality regimes)."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple

from config import ECOSYSTEMS, NUM_ECOSYSTEMS, NUM_QUALITY_REGIME, QUALITY_REGIMES


@dataclass(frozen=True)
class MaterialQualityEntry:
    """Synthetic material-quality specification for (eco_id, qual_id)."""

    eco_id: int
    qual_id: int
    material_category: str
    quality_regime: str
    expected_contam_ppm: int
    max_tol_ppm: int
    effective_yield_bp: int
    preprocessing_cost_per_t: int
    passes_default_gate: bool


def build_material_quality_matrix() -> Tuple[MaterialQualityEntry, ...]:
    """Build 16 x 9 = 144 deterministic material-quality specification entries."""
    entries: List[MaterialQualityEntry] = []
    for eco in ECOSYSTEMS:
        base_c = int(eco.base_reject_thresh_ppm * 0.38)
        for q_id, (q_code, q_add_ppm, q_yield_bp) in enumerate(QUALITY_REGIMES):
            exp_c = base_c + q_add_ppm
            passes = exp_c <= eco.base_reject_thresh_ppm
            eff_y = max(2500, min(9900, (eco.base_yield_bp * q_yield_bp) // 10_000 - (eco.base_degrade_bp // 3)))
            prep_cost = eco.base_process_cost_per_t + (q_id * 18)
            entries.append(
                MaterialQualityEntry(
                    eco_id=eco.eco_id,
                    qual_id=q_id,
                    material_category=eco.material_category,
                    quality_regime=q_code,
                    expected_contam_ppm=exp_c,
                    max_tol_ppm=eco.base_reject_thresh_ppm,
                    effective_yield_bp=eff_y,
                    preprocessing_cost_per_t=prep_cost,
                    passes_default_gate=passes,
                )
            )
    assert len(entries) == NUM_ECOSYSTEMS * NUM_QUALITY_REGIME
    return tuple(entries)


def lookup_material_quality(matrix: Tuple[MaterialQualityEntry, ...], eco_id: int, qual_id: int) -> MaterialQualityEntry:
    """Lookup single entry by (eco_id, qual_id)."""
    return matrix[eco_id * NUM_QUALITY_REGIME + qual_id]


def summarize_quality_pass_rates(matrix: Tuple[MaterialQualityEntry, ...]) -> Dict[str, float]:
    """Compute pass rate across the 16 materials for each quality regime."""
    out: Dict[str, float] = {}
    for q_id, (q_code, _, _) in enumerate(QUALITY_REGIMES):
        sub = [e for e in matrix if e.qual_id == q_id]
        out[q_code] = round(sum(1 for e in sub if e.passes_default_gate) / float(len(sub)), 4)
    return out
