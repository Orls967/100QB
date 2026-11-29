"""Ecosystem-specific process rules, metrics, and control benchmarks for all 16 ecosystems."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple

from config import ECOSYSTEMS, NUM_ECOSYSTEMS
from materials import evaluate_lot_conversion


@dataclass(frozen=True)
class EcosystemMetricResult:
    """Computed ecosystem-specific metrics and control benchmark comparison."""

    eco_id: int
    code: str
    name: str
    primary_metric_name: str
    primary_metric_val: float
    secondary_metric_name: str
    secondary_metric_val: float
    material_in_kg: int
    reused_kg: int
    recovered_kg: int
    rejected_kg: int
    rule_lost_kg: int
    stored_kg: int
    virgin_displaced_kg: int
    recovery_ratio: float
    capacity_util: float
    synth_emission_kg: float
    benchmark_delta: float


def compute_ecosystem_specific_metrics(
    eco_id: int,
    mat_in: int,
    reused: int,
    recovered: int,
    rejected: int,
    lost: int,
    stored: int,
    avg_contam_ppm: float,
    cap_util: float,
    cross_eco_share: float,
) -> EcosystemMetricResult:
    """
    Compute distinct ecosystem-specific primary & secondary metrics using
    each ecosystem's own process rules (not merely relabeling a shared chart).
    """
    eco = ECOSYSTEMS[eco_id]
    useful = reused + recovered
    denom = max(1, mat_in)
    rec_ratio = useful / denom
    reuse_share = reused / max(1, useful)
    reject_rate = rejected / denom
    loss_rate = lost / denom
    contam_norm = avg_contam_ppm / max(1, eco.base_reject_thresh_ppm)

    # Distinct process physics/economics per ecosystem 0..15
    if eco_id == 0:  # SteelLoop: melt quality penalized by tramp-element contam
        primary = max(0.0, min(1.0, 0.96 - 0.18 * contam_norm - 0.08 * loss_rate))
        secondary = rec_ratio
        virgin_disp = int(useful * 0.94)
    elif eco_id == 1:  # AluCycle: remelt efficiency & alloy purity
        primary = max(0.0, min(1.0, rec_ratio * (1.0 - 0.14 * contam_norm)))
        secondary = max(0.0, min(1.0, 0.95 - 0.22 * contam_norm))
        virgin_disp = int(useful * 0.96)
    elif eco_id == 2:  # GlassReturn: cullet reuse & ppm contam
        primary = reused / denom
        secondary = avg_contam_ppm
        virgin_disp = int(reused * 0.98 + recovered * 0.85)
    elif eco_id == 3:  # PolymerSort: sorting yield & resin quality loss
        primary = rec_ratio * (1.0 - 0.12 * reject_rate)
        secondary = loss_rate + 0.15 * contam_norm
        virgin_disp = int(useful * 0.78)
    elif eco_id == 4:  # TextileFiber: fiber recovery & length retention
        primary = rec_ratio
        secondary = max(0.0, min(1.0, 0.91 - 0.25 * loss_rate - 0.10 * reuse_share))
        virgin_disp = int(useful * 0.74)
    elif eco_id == 5:  # BatteryLoop: cathode recovery & cell repurpose ratio
        primary = recovered / denom
        secondary = reuse_share
        virgin_disp = int(reused * 0.95 + recovered * 0.88)
    elif eco_id == 6:  # EwasteHarvest: PCB yield & hazard reject rate
        primary = rec_ratio * (0.92 + 0.08 * cross_eco_share)
        secondary = reject_rate
        virgin_disp = int(useful * 0.86)
    elif eco_id == 7:  # BuildMinerals: recycled aggregate ratio & virgin saved
        primary = rec_ratio
        secondary = (useful * 0.91) / 1000.0
        virgin_disp = int(useful * 0.91)
    elif eco_id == 8:  # TimberCascade: cascade tier depth & reuse rate
        primary = 1.0 + 2.6 * reuse_share + 0.8 * rec_ratio
        secondary = reused / denom
        virgin_disp = int(reused * 0.90 + recovered * 0.72)
    elif eco_id == 9:  # BioCycle: biogas yield index & nutrient recovery
        primary = (recovered / denom) * (1.15 - 0.15 * contam_norm)
        secondary = rec_ratio
        virgin_disp = int(useful * 0.69)
    elif eco_id == 10:  # WaterReuse: water reuse ratio & purification util
        primary = (reused + 0.92 * recovered) / denom
        secondary = cap_util
        virgin_disp = int(useful * 0.97)
    elif eco_id == 11:  # PackReturn: reuse cycle count & loss rate
        primary = 1.0 + (reused / max(1, lost + rejected + 1)) * 0.85
        secondary = loss_rate + reject_rate
        virgin_disp = int(reused * 0.93 + recovered * 0.70)
    elif eco_id == 12:  # WasteHeatExchange: heat match efficiency & thermal GJ
        primary = rec_ratio * (0.85 + 0.15 * cap_util)
        secondary = (useful * 3.6) / 1000.0
        virgin_disp = int(useful * 0.82)
    elif eco_id == 13:  # CriticalMinerals: REE recovery & process loss
        primary = recovered / denom
        secondary = loss_rate
        virgin_disp = int(useful * 0.95)
    elif eco_id == 14:  # RepairMarket: repair match rate & product life ext
        primary = reuse_share * rec_ratio
        secondary = 1.0 + 3.2 * (reused / denom)
        virgin_disp = int(reused * 0.97 + recovered * 0.80)
    else:  # 15: DemolitionExchange: selective deconstruction & structural reuse
        primary = rec_ratio * (0.88 + 0.12 * (1.0 - reject_rate))
        secondary = reused / denom
        virgin_disp = int(reused * 0.92 + recovered * 0.84)

    synth_emission = (useful / 1000.0) * eco.base_emission_kg_per_t + (rejected / 1000.0) * (eco.base_emission_kg_per_t * 1.45)
    benchmark_delta = rec_ratio - eco.benchmark_recovery_target

    return EcosystemMetricResult(
        eco_id=eco.eco_id,
        code=eco.code,
        name=eco.name,
        primary_metric_name=eco.primary_metric,
        primary_metric_val=round(primary, 6),
        secondary_metric_name=eco.secondary_metric,
        secondary_metric_val=round(secondary, 6),
        material_in_kg=mat_in,
        reused_kg=reused,
        recovered_kg=recovered,
        rejected_kg=rejected,
        rule_lost_kg=lost,
        stored_kg=stored,
        virgin_displaced_kg=virgin_disp,
        recovery_ratio=round(rec_ratio, 6),
        capacity_util=round(cap_util, 6),
        synth_emission_kg=round(synth_emission, 3),
        benchmark_delta=round(benchmark_delta, 6),
    )


def run_ecosystem_control_benchmarks() -> Tuple[EcosystemMetricResult, ...]:
    """Run deterministic control benchmark fixtures for each of the 16 ecosystems."""
    results: List[EcosystemMetricResult] = []
    for eco in ECOSYSTEMS:
        lot = evaluate_lot_conversion(
            offered_kg=100_000,
            contam_ppm=int(eco.base_reject_thresh_ppm * 0.42),
            tol_ppm=eco.base_reject_thresh_ppm,
            yield_bp=eco.base_yield_bp,
            degrade_bp=eco.base_degrade_bp,
            avail_cap_kg=120_000,
            direct_reuse_bp=3200 + (eco.eco_id % 5) * 650,
        )
        assert lot.is_balanced()
        res = compute_ecosystem_specific_metrics(
            eco_id=eco.eco_id,
            mat_in=lot.material_in_kg,
            reused=lot.reused_kg,
            recovered=lot.recovered_kg,
            rejected=lot.rejected_kg,
            lost=lot.rule_lost_kg,
            stored=lot.stored_kg,
            avg_contam_ppm=eco.base_reject_thresh_ppm * 0.42,
            cap_util=min(1.0, (lot.reused_kg + lot.recovered_kg) / 120_000.0),
            cross_eco_share=0.25 + (eco.eco_id % 4) * 0.05,
        )
        results.append(res)
    assert len(results) == NUM_ECOSYSTEMS
    return tuple(results)
