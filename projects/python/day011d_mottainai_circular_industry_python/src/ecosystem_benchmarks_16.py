"""Explicit control benchmark specifications and tolerances for all 16 ecosystems."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, Tuple

from config import ECOSYSTEMS, NUM_ECOSYSTEMS
from ecosystem_simulators import run_all_16_ecosystem_diagnostics


@dataclass(frozen=True)
class EcosystemBenchmarkSpec:
    """A-priori control benchmark bounds for one circular ecosystem."""

    eco_id: int
    eco_code: str
    eco_name: str
    min_recovery_ratio: float
    max_recovery_ratio: float
    min_virgin_sub_ratio: float
    max_energy_mj_per_t: float
    primary_kpi_name: str
    min_primary_kpi: float


BENCHMARK_SPECS_16: Tuple[EcosystemBenchmarkSpec, ...] = (
    EcosystemBenchmarkSpec(0, "E0_STEEL_LOOP", "SteelLoop", 0.72, 0.96, 0.65, 6500.0, "melt_quality_index", 0.70),
    EcosystemBenchmarkSpec(1, "E1_ALU_CYCLE", "AluCycle", 0.74, 0.97, 0.68, 5000.0, "remelt_efficiency", 0.68),
    EcosystemBenchmarkSpec(2, "E2_GLASS_RETURN", "GlassReturn", 0.70, 0.95, 0.60, 4000.0, "cullet_reuse_rate", 0.25),
    EcosystemBenchmarkSpec(3, "E3_POLYMER_SORT", "PolymerSort", 0.60, 0.88, 0.45, 7200.0, "polymer_sort_yield", 0.55),
    EcosystemBenchmarkSpec(4, "E4_TEXTILE_FIBER", "TextileFiber", 0.58, 0.86, 0.42, 5800.0, "fiber_recovery_rate", 0.58),
    EcosystemBenchmarkSpec(5, "E5_BATTERY_LOOP", "BatteryLoop", 0.66, 0.92, 0.55, 10500.0, "cathode_recovery_rate", 0.35),
    EcosystemBenchmarkSpec(6, "E6_EWASTE_HARVEST", "EwasteHarvest", 0.64, 0.90, 0.52, 9200.0, "pcb_harvest_yield", 0.64),
    EcosystemBenchmarkSpec(7, "E7_BUILD_MINERALS", "BuildMinerals", 0.78, 0.98, 0.70, 2200.0, "recycled_agg_ratio", 0.78),
    EcosystemBenchmarkSpec(8, "E8_TIMBER_CASCADE", "TimberCascade", 0.70, 0.94, 0.58, 3000.0, "cascade_tier_depth", 1.80),
    EcosystemBenchmarkSpec(9, "E9_BIO_CYCLE", "BioCycle", 0.65, 0.92, 0.44, 3400.0, "biogas_yield_index", 0.50),
    EcosystemBenchmarkSpec(10, "E10_WATER_REUSE", "WaterReuse", 0.80, 0.98, 0.74, 1600.0, "water_reuse_ratio", 0.78),
    EcosystemBenchmarkSpec(11, "E11_PACK_RETURN", "PackReturn", 0.74, 0.96, 0.62, 2600.0, "pack_cycle_count", 1.20),
    EcosystemBenchmarkSpec(12, "E12_WASTE_HEAT_EXCHANGE", "WasteHeatExchange", 0.62, 0.90, 0.50, 1800.0, "heat_match_eff", 0.55),
    EcosystemBenchmarkSpec(13, "E13_CRITICAL_MINERALS", "CriticalMinerals", 0.60, 0.88, 0.52, 13500.0, "ree_recovery_rate", 0.40),
    EcosystemBenchmarkSpec(14, "E14_REPAIR_MARKET", "RepairMarket", 0.72, 0.95, 0.62, 3200.0, "repair_match_rate", 0.30),
    EcosystemBenchmarkSpec(15, "E15_DEMOLITION_EXCHANGE", "DemolitionExchange", 0.72, 0.96, 0.64, 2800.0, "selective_decon_yield", 0.68),
)


def verify_16_ecosystem_benchmarks() -> Dict[str, object]:
    """Run all 16 ecosystem simulators and verify each meets its a-priori benchmark bounds."""
    assert len(BENCHMARK_SPECS_16) == NUM_ECOSYSTEMS
    diags = run_all_16_ecosystem_diagnostics()
    failures = []
    for spec, diag in zip(BENCHMARK_SPECS_16, diags):
        rec = (diag.ledger.reused_kg + diag.ledger.recovered_kg) / max(1, diag.ledger.material_in_kg)
        vsub = diag.virgin_displaced_kg / max(1, diag.ledger.material_in_kg)
        if not (spec.min_recovery_ratio <= rec <= spec.max_recovery_ratio):
            failures.append(f"{spec.eco_code}:rec={rec:.4f}")
        if vsub < spec.min_virgin_sub_ratio:
            failures.append(f"{spec.eco_code}:vsub={vsub:.4f}")
        if diag.primary_kpi_value < spec.min_primary_kpi:
            failures.append(f"{spec.eco_code}:kpi={diag.primary_kpi_value:.4f}")
    return {
        "ecosystems_checked": len(diags),
        "failures": failures,
        "all_passed": len(failures) == 0,
    }
