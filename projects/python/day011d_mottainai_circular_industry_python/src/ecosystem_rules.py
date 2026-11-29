"""Detailed process physics, contamination pathways, and fixtures for all 16 ecosystems."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Callable, Dict, Tuple

from config import ECOSYSTEMS, NUM_ECOSYSTEMS
from materials import MaterialFlowLedger, evaluate_lot_conversion


@dataclass(frozen=True)
class EcosystemProcessProfile:
    """Detailed process parameters and constraints for one circular ecosystem."""

    eco_id: int
    code: str
    name: str
    feedstock_grade: str
    primary_contaminant: str
    thermal_req_c: int
    moisture_limit_bp: int
    cascade_max_tiers: int
    min_lot_kg: int
    max_lot_kg: int
    equipment_bottleneck: str
    virgin_parity_elasticity: float
    synergy_partners: Tuple[int, ...]


ECOSYSTEM_PROCESS_PROFILES: Tuple[EcosystemProcessProfile, ...] = (
    EcosystemProcessProfile(0, "E0_STEEL_LOOP", "SteelLoop", "HMS_1_2_Shredded", "tramp_copper_tin", 1620, 150, 8, 500, 85000, "EAF_Furnace", 0.92, (1, 7, 15)),
    EcosystemProcessProfile(1, "E1_ALU_CYCLE", "AluCycle", "UBC_Wrought_Cast", "iron_silicon_drift", 740, 120, 7, 300, 62000, "Rotary_Remelter", 0.95, (0, 5, 15)),
    EcosystemProcessProfile(2, "E2_GLASS_RETURN", "GlassReturn", "Flint_Amber_Green_Cullet", "ceramic_stone_csp", 1480, 200, 12, 400, 70000, "Optical_Cullet_Sorter", 0.88, (7, 11, 15)),
    EcosystemProcessProfile(3, "E3_POLYMER_SORT", "PolymerSort", "HDPE_PP_PET_Mixed", "pvc_multilayer_film", 240, 350, 4, 250, 48000, "NIR_Extruder_Line", 0.81, (4, 11, 12)),
    EcosystemProcessProfile(4, "E4_TEXTILE_FIBER", "TextileFiber", "Cotton_Polyester_Blend", "elastane_dye_finish", 160, 450, 3, 180, 36000, "Mechanical_Garnetter", 0.76, (3, 9, 11)),
    EcosystemProcessProfile(5, "E5_BATTERY_LOOP", "BatteryLoop", "NMC_LFP_Spent_Packs", "electrolyte_fluoride", 420, 80, 5, 150, 28000, "Hydromet_Leach_Train", 0.93, (1, 6, 13)),
    EcosystemProcessProfile(6, "E6_EWASTE_HARVEST", "EwasteHarvest", "Populated_PCBs_Assemblies", "brominated_lead_solder", 380, 100, 4, 100, 24000, "Automated_Dismantler", 0.89, (0, 1, 5, 13)),
    EcosystemProcessProfile(7, "E7_BUILD_MINERALS", "BuildMinerals", "Concrete_Masonry_Rubble", "gypsum_sulfate_wood", 90, 900, 2, 2000, 180000, "Impact_Crusher_Screen", 0.84, (0, 2, 8, 15)),
    EcosystemProcessProfile(8, "E8_TIMBER_CASCADE", "TimberCascade", "Structural_Glulam_Pallet", "cca_creosote_fastener", 110, 1200, 5, 800, 95000, "XRay_Nail_Planer", 0.79, (7, 9, 11, 15)),
    EcosystemProcessProfile(9, "E9_BIO_CYCLE", "BioCycle", "Food_Agro_Sludge", "plastic_heavy_metal", 55, 7500, 2, 1200, 120000, "Anaerobic_Digester", 0.72, (4, 8, 10)),
    EcosystemProcessProfile(10, "E10_WATER_REUSE", "WaterReuse", "Industrial_Effluent_Grey", "tds_cod_surfactant", 35, 10000, 9, 5000, 250000, "RO_MBR_Polisher", 0.96, (0, 1, 3, 9, 12)),
    EcosystemProcessProfile(11, "E11_PACK_RETURN", "PackReturn", "IBC_Pallet_Crate_Pool", "residue_label_damage", 65, 600, 15, 200, 54000, "Automated_Wash_Inspect", 0.87, (2, 3, 4, 8)),
    EcosystemProcessProfile(12, "E12_WASTE_HEAT_EXCHANGE", "WasteHeatExchange", "Low_Med_Grade_Exhaust", "fouling_acid_dewpoint", 220, 500, 3, 1000, 140000, "Plate_Heat_Exchanger", 0.83, (0, 1, 2, 10)),
    EcosystemProcessProfile(13, "E13_CRITICAL_MINERALS", "CriticalMinerals", "NdFeB_Magnet_Slag", "oxide_cross_contamination", 850, 60, 6, 80, 18000, "Solvent_Extraction_Cell", 0.97, (5, 6, 14)),
    EcosystemProcessProfile(14, "E14_REPAIR_MARKET", "RepairMarket", "Modular_Industrial_Drives", "pcb_corrosion_wear", 45, 250, 6, 50, 15000, "Diagnostic_Test_Bench", 0.91, (5, 6, 13)),
    EcosystemProcessProfile(15, "E15_DEMOLITION_EXCHANGE", "DemolitionExchange", "Steel_Beam_Facade_Panels", "asbestos_mortar_bond", 40, 800, 4, 1500, 160000, "Selective_Crane_Rig", 0.86, (0, 1, 2, 7, 8)),
)


def evaluate_ecosystem_lot(eco_id: int, offered_kg: int, contam_ppm: int, avail_cap_kg: int) -> MaterialFlowLedger:
    """Evaluate a lot using the ecosystem's specific process profile and tolerances."""
    eco = ECOSYSTEMS[eco_id]
    prof = ECOSYSTEM_PROCESS_PROFILES[eco_id]
    clamped_offer = 0 if offered_kg < prof.min_lot_kg else min(offered_kg, prof.max_lot_kg)
    direct_reuse_bp = 2800 + (prof.cascade_max_tiers * 220)
    return evaluate_lot_conversion(
        offered_kg=clamped_offer,
        contam_ppm=contam_ppm,
        tol_ppm=eco.base_reject_thresh_ppm,
        yield_bp=eco.base_yield_bp,
        degrade_bp=eco.base_degrade_bp,
        avail_cap_kg=avail_cap_kg,
        direct_reuse_bp=min(7500, direct_reuse_bp),
    )


def verify_all_16_ecosystem_fixtures() -> Dict[str, Dict[str, object]]:
    """Run deterministic hand-checked lot fixtures for each of the 16 ecosystems."""
    out: Dict[str, Dict[str, object]] = {}
    for prof in ECOSYSTEM_PROCESS_PROFILES:
        eco = ECOSYSTEMS[prof.eco_id]
        # Clean fixture
        clean = evaluate_ecosystem_lot(
            prof.eco_id,
            offered_kg=min(prof.max_lot_kg, max(prof.min_lot_kg * 4, 10_000)),
            contam_ppm=int(eco.base_reject_thresh_ppm * 0.35),
            avail_cap_kg=200_000,
        )
        # Contaminated rejection fixture
        rejected = evaluate_ecosystem_lot(
            prof.eco_id,
            offered_kg=min(prof.max_lot_kg, max(prof.min_lot_kg * 4, 10_000)),
            contam_ppm=eco.base_reject_thresh_ppm + 500,
            avail_cap_kg=200_000,
        )
        assert clean.is_balanced() and (clean.reused_kg + clean.recovered_kg) > 0
        assert rejected.is_balanced() and rejected.rejected_kg == rejected.material_in_kg
        out[eco.code] = {
            "clean_in": clean.material_in_kg,
            "clean_useful": clean.reused_kg + clean.recovered_kg,
            "rejected_kg": rejected.rejected_kg,
            "equipment_bottleneck": prof.equipment_bottleneck,
            "synergy_count": len(prof.synergy_partners),
        }
    assert len(out) == NUM_ECOSYSTEMS
    return out
