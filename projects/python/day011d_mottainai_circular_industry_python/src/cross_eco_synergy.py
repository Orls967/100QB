"""Explicit cross-ecosystem industrial symbiosis byproduct exchange rules."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple

from config import ECOSYSTEMS, NUM_ECOSYSTEMS


@dataclass(frozen=True)
class CrossEcosystemLink:
    """Physical/conceptual byproduct exchange pathway between two ecosystems."""

    from_eco_id: int
    to_eco_id: int
    from_code: str
    to_code: str
    exchange_stream: str
    synergy_bonus_bp: int
    virgin_offset_factor: float


CROSS_ECOSYSTEM_LINKS: Tuple[CrossEcosystemLink, ...] = (
    CrossEcosystemLink(0, 7, "E0_STEEL_LOOP", "E7_BUILD_MINERALS", "EAF_slag_aggregate", 950, 0.88),
    CrossEcosystemLink(0, 15, "E0_STEEL_LOOP", "E15_DEMOLITION_EXCHANGE", "reconditioned_structural_steel", 1100, 0.93),
    CrossEcosystemLink(1, 0, "E1_ALU_CYCLE", "E0_STEEL_LOOP", "deoxidizer_alu_dross", 780, 0.84),
    CrossEcosystemLink(1, 5, "E1_ALU_CYCLE", "E5_BATTERY_LOOP", "battery_enclosure_alloy", 920, 0.91),
    CrossEcosystemLink(2, 7, "E2_GLASS_RETURN", "E7_BUILD_MINERALS", "pozzolanic_glass_powder", 840, 0.85),
    CrossEcosystemLink(2, 11, "E2_GLASS_RETURN", "E11_PACK_RETURN", "reusable_glass_containers", 960, 0.92),
    CrossEcosystemLink(3, 4, "E3_POLYMER_SORT", "E4_TEXTILE_FIBER", "rPET_flake_to_filament", 890, 0.82),
    CrossEcosystemLink(3, 11, "E3_POLYMER_SORT", "E11_PACK_RETURN", "HDPE_pallet_crate_molding", 1020, 0.89),
    CrossEcosystemLink(4, 9, "E4_TEXTILE_FIBER", "E9_BIO_CYCLE", "natural_cellulose_compost", 680, 0.71),
    CrossEcosystemLink(5, 13, "E5_BATTERY_LOOP", "E13_CRITICAL_MINERALS", "black_mass_Co_Ni_Li_feed", 1250, 0.96),
    CrossEcosystemLink(6, 13, "E6_EWASTE_HARVEST", "E13_CRITICAL_MINERALS", "REE_PGM_pcb_concentrate", 1200, 0.95),
    CrossEcosystemLink(6, 14, "E6_EWASTE_HARVEST", "E14_REPAIR_MARKET", "harvested_IC_power_modules", 1080, 0.92),
    CrossEcosystemLink(7, 15, "E7_BUILD_MINERALS", "E15_DEMOLITION_EXCHANGE", "precast_concrete_backfill", 910, 0.87),
    CrossEcosystemLink(8, 7, "E8_TIMBER_CASCADE", "E7_BUILD_MINERALS", "wood_ash_binder_additive", 720, 0.76),
    CrossEcosystemLink(8, 9, "E8_TIMBER_CASCADE", "E9_BIO_CYCLE", "untreated_sawdust_biodigester", 860, 0.81),
    CrossEcosystemLink(9, 12, "E9_BIO_CYCLE", "E12_WASTE_HEAT_EXCHANGE", "biogas_CHP_thermal_feed", 990, 0.86),
    CrossEcosystemLink(10, 0, "E10_WATER_REUSE", "E0_STEEL_LOOP", "reclaimed_EAF_cooling_water", 1040, 0.94),
    CrossEcosystemLink(10, 1, "E10_WATER_REUSE", "E1_ALU_CYCLE", "reclaimed_quench_water", 980, 0.92),
    CrossEcosystemLink(10, 3, "E10_WATER_REUSE", "E3_POLYMER_SORT", "closed_loop_wash_water", 940, 0.90),
    CrossEcosystemLink(11, 8, "E11_PACK_RETURN", "E8_TIMBER_CASCADE", "retired_wooden_pallet_cascade", 970, 0.88),
    CrossEcosystemLink(12, 9, "E12_WASTE_HEAT_EXCHANGE", "E9_BIO_CYCLE", "digester_mesophilic_heating", 1010, 0.85),
    CrossEcosystemLink(12, 10, "E12_WASTE_HEAT_EXCHANGE", "E10_WATER_REUSE", "thermal_ZLD_evaporation_heat", 1060, 0.89),
    CrossEcosystemLink(13, 5, "E13_CRITICAL_MINERALS", "E5_BATTERY_LOOP", "refined_cathode_precursor", 1180, 0.95),
    CrossEcosystemLink(14, 5, "E14_REPAIR_MARKET", "E5_BATTERY_LOOP", "refurbished_BMS_modules", 1050, 0.91),
    CrossEcosystemLink(15, 0, "E15_DEMOLITION_EXCHANGE", "E0_STEEL_LOOP", "demolition_heavy_rebar_scrap", 1120, 0.94),
    CrossEcosystemLink(15, 8, "E15_DEMOLITION_EXCHANGE", "E8_TIMBER_CASCADE", "salvaged_glulam_beams", 1090, 0.91),
)


def build_synergy_lookup() -> Dict[Tuple[int, int], CrossEcosystemLink]:
    """Index all cross-ecosystem exchange pathways by (from_eco_id, to_eco_id)."""
    return {(lnk.from_eco_id, lnk.to_eco_id): lnk for lnk in CROSS_ECOSYSTEM_LINKS}


def audit_cross_ecosystem_coverage() -> Dict[str, object]:
    """Verify all 16 ecosystems participate in at least one cross-ecosystem link."""
    participating = set()
    for lnk in CROSS_ECOSYSTEM_LINKS:
        participating.add(lnk.from_eco_id)
        participating.add(lnk.to_eco_id)
    return {
        "total_links": len(CROSS_ECOSYSTEM_LINKS),
        "participating_ecosystems": len(participating),
        "all_16_connected": len(participating) == NUM_ECOSYSTEMS,
    }
