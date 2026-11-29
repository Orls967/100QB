"""Role, ecosystem, and policy benchmark builders and replay verification."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Sequence, Tuple
import numpy as np

from config import ECOSYSTEMS, NUM_ECOSYSTEMS, NUM_POLICIES, NUM_ROLE_FAMILIES, NUM_ROLES
from interactions import AllPairsTables, ScenarioEvalResult, evaluate_scenario
from policies import POLICY_SPECS
from roles_catalog import ROLE_FAMILIES, RoleSpec


@dataclass(frozen=True)
class RoleFamilyBenchmark:
    """Aggregated interaction benchmark for one of the 22 role families."""

    family_id: str
    family_name: str
    num_roles: int
    mean_compat_bp: float
    total_directed_offers: int
    mean_offer_kg: float


def compute_role_family_benchmarks(
    roles: Tuple[RoleSpec, ...],
    tables: AllPairsTables,
    ent_role_idx: np.ndarray,
) -> Tuple[RoleFamilyBenchmark, ...]:
    """Compute directed-pair benchmarks for all 22 role families."""
    fam_from = ent_role_idx[tables.pair_from] // 8
    counts = np.bincount(fam_from, minlength=NUM_ROLE_FAMILIES)
    compat_sums = np.bincount(fam_from, weights=tables.compat_bp, minlength=NUM_ROLE_FAMILIES)
    offer_sums = np.bincount(fam_from, weights=tables.base_offer_kg, minlength=NUM_ROLE_FAMILIES)

    out: List[RoleFamilyBenchmark] = []
    for f_idx, (fam_id, fam_name, _, _) in enumerate(ROLE_FAMILIES):
        c = max(1, int(counts[f_idx]))
        out.append(
            RoleFamilyBenchmark(
                family_id=fam_id,
                family_name=fam_name,
                num_roles=8,
                mean_compat_bp=round(float(compat_sums[f_idx]) / c, 2),
                total_directed_offers=int(counts[f_idx]),
                mean_offer_kg=round(float(offer_sums[f_idx]) / c, 2),
            )
        )
    assert len(out) == NUM_ROLE_FAMILIES
    return tuple(out)


def verify_scenario_replay(
    tables: AllPairsTables,
    sample_results: Sequence[ScenarioEvalResult],
) -> Dict[str, object]:
    """Deterministically replay a sample of scenarios and verify bit-exact match."""
    mismatches = 0
    for orig in sample_results:
        replayed = evaluate_scenario(
            tables,
            orig.sc_id,
            orig.dis_id,
            orig.qual_id,
            orig.vpr_id,
            orig.rlog_id,
            orig.cont_id,
            orig.pol_id,
        )
        if (
            replayed.mat_in_kg != orig.mat_in_kg
            or replayed.reused_kg != orig.reused_kg
            or replayed.recovered_kg != orig.recovered_kg
            or replayed.rejected_kg != orig.rejected_kg
            or replayed.recovery_ratio != orig.recovery_ratio
        ):
            mismatches += 1
    return {
        "replayed_count": len(sample_results),
        "mismatches": mismatches,
        "replay_exact": mismatches == 0,
    }


def format_run_report_markdown(
    total_scenarios: int,
    elapsed_sec: float,
    csv_hash: str,
    svg_hash: str,
    eco_ratios: Sequence[float],
    pol_means: Sequence[float],
) -> str:
    """Format concise Markdown run report for stage S88."""
    lines = [
        "# Mottainai Run Report (day011d)",
        "",
        f"- **Scenarios evaluated**: `{total_scenarios}`",
        f"- **Elapsed**: `{elapsed_sec:.2f} s`",
        f"- **Det-CSV-FNV1a**: `{csv_hash}`",
        f"- **Det-SVG-FNV1a**: `{svg_hash}`",
        "",
        "## Policy Mean Recovery Ratio",
        "",
    ]
    for idx, p in enumerate(POLICY_SPECS):
        val = pol_means[idx] if idx < len(pol_means) else 0.0
        lines.append(f"- `{p.code}`: `{val:.6f}`")
    lines.extend(["", "## Ecosystem Recovery Ratio", ""])
    for idx, e in enumerate(ECOSYSTEMS):
        val = eco_ratios[idx] if idx < len(eco_ratios) else 0.0
        lines.append(f"- `{e.code}` ({e.name}): `{val:.6f}`")
    return "\n".join(lines) + "\n"
