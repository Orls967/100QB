"""Dedicated process-level simulators and diagnostic benchmarks for all 16 ecosystems."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple

from config import ECOSYSTEMS, NUM_ECOSYSTEMS
from materials import MaterialFlowLedger, evaluate_lot_conversion


@dataclass(frozen=True)
class EcosystemProcessDiagnostic:
    """Detailed process-level diagnostic output for one circular ecosystem."""

    eco_id: int
    code: str
    name: str
    ledger: MaterialFlowLedger
    virgin_displaced_kg: int
    process_energy_mj: float
    synthetic_co2e_kg: float
    virgin_co2e_avoided_kg: float
    net_cost_usd_eq: float
    primary_kpi_name: str
    primary_kpi_value: float
    secondary_kpi_name: str
    secondary_kpi_value: float
    passes_benchmark: bool


def _run_base_lot(eco_id: int, offered_kg: int, contam_ppm: int, cap_kg: int, reuse_bp: int) -> MaterialFlowLedger:
    eco = ECOSYSTEMS[eco_id]
    return evaluate_lot_conversion(
        offered_kg=offered_kg,
        contam_ppm=contam_ppm,
        tol_ppm=eco.base_reject_thresh_ppm,
        yield_bp=eco.base_yield_bp,
        degrade_bp=eco.base_degrade_bp,
        avail_cap_kg=cap_kg,
        direct_reuse_bp=reuse_bp,
    )


def simulate_steel_loop(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E0 SteelLoop: Electric Arc Furnace scrap recovery & tramp copper/tin melt quality."""
    eco = ECOSYSTEMS[0]
    lot = _run_base_lot(0, offered_kg, contam_ppm, cap_kg, 2600)
    useful = lot.reused_kg + lot.recovered_kg
    cu_sn_penalty = min(0.35, contam_ppm / max(1.0, float(eco.base_reject_thresh_ppm)) * 0.22)
    melt_quality = max(0.0, round(0.97 - cu_sn_penalty - (lot.rule_lost_kg / max(1, lot.material_in_kg)) * 0.12, 6))
    rec_rate = round(useful / max(1, lot.material_in_kg), 6)
    v_disp = int(useful * 0.94)
    energy_mj = useful * 5.8 + lot.rejected_kg * 0.4
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 45.0
    return EcosystemProcessDiagnostic(
        0, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, melt_quality, eco.secondary_metric, rec_rate, rec_rate >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_alu_cycle(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E1 AluCycle: Alloy separation & rotary remelting efficiency."""
    eco = ECOSYSTEMS[1]
    lot = _run_base_lot(1, offered_kg, contam_ppm, cap_kg, 2900)
    useful = lot.reused_kg + lot.recovered_kg
    rec_rate = useful / max(1, lot.material_in_kg)
    fe_si_ratio = contam_ppm / max(1.0, float(eco.base_reject_thresh_ppm))
    remelt_eff = round(max(0.0, rec_rate * (1.0 - 0.15 * fe_si_ratio)), 6)
    alloy_purity = round(max(0.0, 0.96 - 0.24 * fe_si_ratio), 6)
    v_disp = int(useful * 0.96)
    energy_mj = useful * 4.2 + lot.rejected_kg * 0.5
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 52.0
    return EcosystemProcessDiagnostic(
        1, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, remelt_eff, eco.secondary_metric, alloy_purity, rec_rate >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_glass_return(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E2 GlassReturn: Cullet optical sorting, ceramic contamination, and furnace reuse."""
    eco = ECOSYSTEMS[2]
    lot = _run_base_lot(2, offered_kg, contam_ppm, cap_kg, 4400)
    useful = lot.reused_kg + lot.recovered_kg
    cullet_reuse = round(lot.reused_kg / max(1, lot.material_in_kg), 6)
    v_disp = int(lot.reused_kg * 0.98 + lot.recovered_kg * 0.85)
    energy_mj = useful * 3.1 + lot.rejected_kg * 0.3
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 35.0
    return EcosystemProcessDiagnostic(
        2, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, cullet_reuse, eco.secondary_metric, float(contam_ppm), (useful / max(1, lot.material_in_kg)) >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_polymer_sort(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E3 PolymerSort: Mixed-resin NIR sorting & chain-scission quality loss."""
    eco = ECOSYSTEMS[3]
    lot = _run_base_lot(3, offered_kg, contam_ppm, cap_kg, 2100)
    useful = lot.reused_kg + lot.recovered_kg
    rec_rate = useful / max(1, lot.material_in_kg)
    rej_rate = lot.rejected_kg / max(1, lot.material_in_kg)
    sort_yield = round(rec_rate * (1.0 - 0.12 * rej_rate), 6)
    q_loss = round((lot.rule_lost_kg / max(1, lot.material_in_kg)) + 0.14 * (contam_ppm / max(1.0, float(eco.base_reject_thresh_ppm))), 6)
    v_disp = int(useful * 0.78)
    energy_mj = useful * 6.4 + lot.rejected_kg * 0.8
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 65.0
    return EcosystemProcessDiagnostic(
        3, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, sort_yield, eco.secondary_metric, q_loss, rec_rate >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_textile_fiber(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E4 TextileFiber: Mechanical garnetting & synthetic fiber staple length retention."""
    eco = ECOSYSTEMS[4]
    lot = _run_base_lot(4, offered_kg, contam_ppm, cap_kg, 2400)
    useful = lot.reused_kg + lot.recovered_kg
    rec_rate = round(useful / max(1, lot.material_in_kg), 6)
    loss_rate = lot.rule_lost_kg / max(1, lot.material_in_kg)
    length_ret = round(max(0.0, 0.91 - 0.28 * loss_rate), 6)
    v_disp = int(useful * 0.74)
    energy_mj = useful * 4.9 + lot.rejected_kg * 0.6
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 58.0
    return EcosystemProcessDiagnostic(
        4, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, rec_rate, eco.secondary_metric, length_ret, rec_rate >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_battery_loop(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E5 BatteryLoop: Cathode hydrometallurgical recovery & second-life cell repurposing."""
    eco = ECOSYSTEMS[5]
    lot = _run_base_lot(5, offered_kg, contam_ppm, cap_kg, 3400)
    useful = lot.reused_kg + lot.recovered_kg
    cathode_rec = round(lot.recovered_kg / max(1, lot.material_in_kg), 6)
    cell_repurp = round(lot.reused_kg / max(1, useful), 6)
    v_disp = int(lot.reused_kg * 0.95 + lot.recovered_kg * 0.88)
    energy_mj = useful * 9.5 + lot.rejected_kg * 1.4
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 140.0
    return EcosystemProcessDiagnostic(
        5, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, cathode_rec, eco.secondary_metric, cell_repurp, (useful / max(1, lot.material_in_kg)) >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_ewaste_harvest(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E6 EwasteHarvest: PCB component harvesting & brominated/lead hazard rejection."""
    eco = ECOSYSTEMS[6]
    lot = _run_base_lot(6, offered_kg, contam_ppm, cap_kg, 3100)
    useful = lot.reused_kg + lot.recovered_kg
    pcb_yield = round(useful / max(1, lot.material_in_kg), 6)
    haz_rej = round(lot.rejected_kg / max(1, lot.material_in_kg), 6)
    v_disp = int(useful * 0.86)
    energy_mj = useful * 8.2 + lot.rejected_kg * 1.2
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 125.0
    return EcosystemProcessDiagnostic(
        6, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, pcb_yield, eco.secondary_metric, haz_rej, pcb_yield >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_build_minerals(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E7 BuildMinerals: Crushed concrete/masonry aggregate & virgin quarry displacement."""
    eco = ECOSYSTEMS[7]
    lot = _run_base_lot(7, offered_kg, contam_ppm, cap_kg, 4800)
    useful = lot.reused_kg + lot.recovered_kg
    agg_ratio = round(useful / max(1, lot.material_in_kg), 6)
    v_disp = int(useful * 0.91)
    energy_mj = useful * 1.4 + lot.rejected_kg * 0.2
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 22.0
    return EcosystemProcessDiagnostic(
        7, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, agg_ratio, eco.secondary_metric, round(v_disp / 1000.0, 3), agg_ratio >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_timber_cascade(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E8 TimberCascade: Multi-tier structural timber reuse before particleboard/energy."""
    eco = ECOSYSTEMS[8]
    lot = _run_base_lot(8, offered_kg, contam_ppm, cap_kg, 4200)
    useful = lot.reused_kg + lot.recovered_kg
    rec_rate = useful / max(1, lot.material_in_kg)
    reuse_share = lot.reused_kg / max(1, useful)
    tier_depth = round(1.0 + 2.6 * reuse_share + 0.8 * rec_rate, 6)
    timber_reuse = round(lot.reused_kg / max(1, lot.material_in_kg), 6)
    v_disp = int(lot.reused_kg * 0.90 + lot.recovered_kg * 0.72)
    energy_mj = useful * 2.1 + lot.rejected_kg * 0.3
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 28.0
    return EcosystemProcessDiagnostic(
        8, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, tier_depth, eco.secondary_metric, timber_reuse, rec_rate >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_bio_cycle(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E9 BioCycle: Anaerobic digestion biogas yield & digestate nutrient recovery."""
    eco = ECOSYSTEMS[9]
    lot = _run_base_lot(9, offered_kg, contam_ppm, cap_kg, 1800)
    useful = lot.reused_kg + lot.recovered_kg
    contam_norm = contam_ppm / max(1.0, float(eco.base_reject_thresh_ppm))
    biogas_idx = round((lot.recovered_kg / max(1, lot.material_in_kg)) * max(0.5, 1.15 - 0.15 * contam_norm), 6)
    nutr_rec = round(useful / max(1, lot.material_in_kg), 6)
    v_disp = int(useful * 0.69)
    energy_mj = useful * 2.5 + lot.rejected_kg * 0.4
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 32.0
    return EcosystemProcessDiagnostic(
        9, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, biogas_idx, eco.secondary_metric, nutr_rec, nutr_rec >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_water_reuse(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E10 WaterReuse: Closed-loop RO/MBR purification & industrial greywater reuse."""
    eco = ECOSYSTEMS[10]
    lot = _run_base_lot(10, offered_kg, contam_ppm, cap_kg, 5200)
    useful = lot.reused_kg + lot.recovered_kg
    water_reuse = round((lot.reused_kg + 0.92 * lot.recovered_kg) / max(1, lot.material_in_kg), 6)
    purif_util = round(min(1.0, useful / max(1, cap_kg)), 6)
    v_disp = int(useful * 0.97)
    energy_mj = useful * 0.9 + lot.rejected_kg * 0.2
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 18.0
    return EcosystemProcessDiagnostic(
        10, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, water_reuse, eco.secondary_metric, purif_util, water_reuse >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_pack_return(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E11 PackReturn: Reusable IBC/pallet/crate pool cycles & attrition loss rate."""
    eco = ECOSYSTEMS[11]
    lot = _run_base_lot(11, offered_kg, contam_ppm, cap_kg, 5800)
    useful = lot.reused_kg + lot.recovered_kg
    cyc_count = round(1.0 + (lot.reused_kg / max(1, lot.rule_lost_kg + lot.rejected_kg + 1)) * 0.85, 6)
    loss_rate = round((lot.rule_lost_kg + lot.rejected_kg) / max(1, lot.material_in_kg), 6)
    v_disp = int(lot.reused_kg * 0.93 + lot.recovered_kg * 0.70)
    energy_mj = useful * 1.8 + lot.rejected_kg * 0.3
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 24.0
    return EcosystemProcessDiagnostic(
        11, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, cyc_count, eco.secondary_metric, loss_rate, (useful / max(1, lot.material_in_kg)) >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_waste_heat_exchange(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E12 WasteHeatExchange: Industrial source-sink thermal header matching."""
    eco = ECOSYSTEMS[12]
    lot = _run_base_lot(12, offered_kg, contam_ppm, cap_kg, 3600)
    useful = lot.reused_kg + lot.recovered_kg
    cap_util = min(1.0, useful / max(1, cap_kg))
    heat_eff = round((useful / max(1, lot.material_in_kg)) * (0.85 + 0.15 * cap_util), 6)
    thermal_gj = round((useful * 3.6) / 1000.0, 3)
    v_disp = int(useful * 0.82)
    energy_mj = useful * 1.1 + lot.rejected_kg * 0.1
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 15.0
    return EcosystemProcessDiagnostic(
        12, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, heat_eff, eco.secondary_metric, thermal_gj, (useful / max(1, lot.material_in_kg)) >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_critical_minerals(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E13 CriticalMinerals: Rare-earth magnet & PGM recovery vs solvent-extraction loss."""
    eco = ECOSYSTEMS[13]
    lot = _run_base_lot(13, offered_kg, contam_ppm, cap_kg, 2200)
    useful = lot.reused_kg + lot.recovered_kg
    ree_rec = round(lot.recovered_kg / max(1, lot.material_in_kg), 6)
    proc_loss = round(lot.rule_lost_kg / max(1, lot.material_in_kg), 6)
    v_disp = int(useful * 0.95)
    energy_mj = useful * 12.4 + lot.rejected_kg * 1.8
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 190.0
    return EcosystemProcessDiagnostic(
        13, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, ree_rec, eco.secondary_metric, proc_loss, (useful / max(1, lot.material_in_kg)) >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_repair_market(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E14 RepairMarket: Faulty industrial subassembly triage & repair bench matching."""
    eco = ECOSYSTEMS[14]
    lot = _run_base_lot(14, offered_kg, contam_ppm, cap_kg, 5400)
    useful = lot.reused_kg + lot.recovered_kg
    repair_match = round((lot.reused_kg / max(1, useful)) * (useful / max(1, lot.material_in_kg)), 6)
    life_ext = round(1.0 + 3.2 * (lot.reused_kg / max(1, lot.material_in_kg)), 6)
    v_disp = int(lot.reused_kg * 0.97 + lot.recovered_kg * 0.80)
    energy_mj = useful * 2.3 + lot.rejected_kg * 0.5
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 60.0
    return EcosystemProcessDiagnostic(
        14, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, repair_match, eco.secondary_metric, life_ext, (useful / max(1, lot.material_in_kg)) >= eco.benchmark_recovery_target * 0.85,
    )


def simulate_demolition_exchange(offered_kg: int, contam_ppm: int, cap_kg: int) -> EcosystemProcessDiagnostic:
    """E15 DemolitionExchange: Selective structural deconstruction & beam/facade reuse."""
    eco = ECOSYSTEMS[15]
    lot = _run_base_lot(15, offered_kg, contam_ppm, cap_kg, 4900)
    useful = lot.reused_kg + lot.recovered_kg
    rec_rate = useful / max(1, lot.material_in_kg)
    rej_rate = lot.rejected_kg / max(1, lot.material_in_kg)
    decon_yield = round(rec_rate * (0.88 + 0.12 * (1.0 - rej_rate)), 6)
    struct_reuse = round(lot.reused_kg / max(1, lot.material_in_kg), 6)
    v_disp = int(lot.reused_kg * 0.92 + lot.recovered_kg * 0.84)
    energy_mj = useful * 1.9 + lot.rejected_kg * 0.4
    co2 = (useful / 1000.0) * eco.base_emission_kg_per_t
    v_co2 = (v_disp / 1000.0) * eco.virgin_emission_kg_per_t
    cost = (useful / 1000.0) * eco.base_process_cost_per_t + (lot.rejected_kg / 1000.0) * 42.0
    return EcosystemProcessDiagnostic(
        15, eco.code, eco.name, lot, v_disp, round(energy_mj, 2), round(co2, 2), round(v_co2, 2), round(cost, 2),
        eco.primary_metric, decon_yield, eco.secondary_metric, struct_reuse, rec_rate >= eco.benchmark_recovery_target * 0.85,
    )


ECOSYSTEM_SIMULATORS = (
    simulate_steel_loop,
    simulate_alu_cycle,
    simulate_glass_return,
    simulate_polymer_sort,
    simulate_textile_fiber,
    simulate_battery_loop,
    simulate_ewaste_harvest,
    simulate_build_minerals,
    simulate_timber_cascade,
    simulate_bio_cycle,
    simulate_water_reuse,
    simulate_pack_return,
    simulate_waste_heat_exchange,
    simulate_critical_minerals,
    simulate_repair_market,
    simulate_demolition_exchange,
)


def run_all_16_ecosystem_diagnostics(offered_kg: int = 50_000, cap_kg: int = 80_000) -> Tuple[EcosystemProcessDiagnostic, ...]:
    """Run all 16 dedicated ecosystem simulators at nominal 40% contamination tolerance."""
    out: List[EcosystemProcessDiagnostic] = []
    for eco_id, sim_fn in enumerate(ECOSYSTEM_SIMULATORS):
        contam = int(ECOSYSTEMS[eco_id].base_reject_thresh_ppm * 0.40)
        diag = sim_fn(offered_kg, contam, cap_kg)
        assert diag.ledger.is_balanced()
        out.append(diag)
    assert len(out) == NUM_ECOSYSTEMS
    return tuple(out)
