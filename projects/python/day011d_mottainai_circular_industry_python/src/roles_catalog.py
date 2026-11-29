"""Canonical catalog of 176 roles (22 families x 8 roles) for Mottainai."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Dict, List, Tuple
import numpy as np

from config import NUM_ROLES, NUM_ROLE_FAMILIES, ROLES_PER_FAMILY


@dataclass(frozen=True)
class RoleSpec:
    """Canonical role definition."""

    role_id: str
    role_idx: int
    family_id: str
    family_idx: int
    family_name: str
    role_name: str
    jobdesk: str
    capacity_tier: int          # 1..5
    auth_level: int             # 1..4
    allowed_actions: Tuple[str, ...]
    supply_weight_bp: int       # propensity to offer secondary material
    demand_weight_bp: int       # propensity to absorb secondary material
    assay_precision_bp: int     # quality inspection accuracy


ROLE_FAMILIES: Tuple[Tuple[str, str, str, Tuple[str, ...]], ...] = (
    ("F00", "WasteSupply", "Pemasok Sisa Produksi", (
        "BYPRODUCT_GENERATOR", "SCRAP_STREAM_OWNER", "OFFSPEC_BATCH_ISSUER", "SLAG_RESIDUE_PRODUCER",
        "TRIMMING_WASTE_HOST", "SPENT_SOLVENT_HOLDER", "THERMAL_EXHAUST_SOURCE", "EFFLUENT_OUTFLOW_OP",
    )),
    ("F01", "Collection", "Kolektor Material Sekunder", (
        "ZONE_AGGREGATOR", "CURBSIDE_INDUSTRIAL_PICKUP", "BULK_BIN_COLLECTOR", "HAZMAT_SEGREGATION_HAULER",
        "CONTAINER_RETURN_RUNNER", "DEMOLITION_SITE_SWEEPER", "EWASTE_CAGE_COLLECTOR", "ORGANICS_ROUTE_COLLECTOR",
    )),
    ("F02", "Sorting", "Pemilah Aliran Campuran", (
        "OPTICAL_POLYMER_SORTER", "EDDY_CURRENT_SEPARATOR", "MAGNETIC_FERROUS_PICKER", "CULLET_COLOR_GRADER",
        "TEXTILE_FIBER_CLASSIFIER", "ALLOY_SPECTRAL_SORTER", "TIMBER_GRADE_SPLITTER", "PCB_COMPONENT_STRIPPER",
    )),
    ("F03", "QualityAssay", "Penguji Mutu & Kontaminasi", (
        "CONTAM_PPM_LAB", "TENSILE_FIBER_TESTER", "MELT_VISCOSITY_ASSAYER", "CELL_SOH_DIAGNOSTICIAN",
        "MOISTURE_ASH_ANALYZER", "HEAVY_METAL_SCREENER", "STRUCTURAL_NDT_INSPECTOR", "WATER_TURBIDITY_AUDITOR",
    )),
    ("F04", "Preprocessing", "Pengolah Awal & Kondisioning", (
        "SHREDDER_BALER_OP", "THERMAL_DECOAT_UNIT", "CHEMICAL_WASH_PLANT", "BRIQUETTING_COMPACTOR",
        "CRUSHING_SIEVING_MILL", "PYROLYSIS_PRETREATER", "HYDROMET_LEACH_PREP", "DEWATERING_DRYER_OP",
    )),
    ("F05", "Remanufacturing", "Remanufaktur Komponen", (
        "CORE_TEARDOWN_CELL", "PRECISION_RESURFACER", "BATTERY_PACK_REBUILDER", "MOTOR_REWIND_SHOP",
        "SUBASSEMBLY_RECERTIFIER", "MODULAR_HOUSING_REFITTER", "TOOLING_REGRIND_UNIT", "REMAN_TEST_BENCH",
    )),
    ("F06", "RepairOps", "Reparasi & Perpanjangan Umur", (
        "DIAGNOSTIC_TRIAGE_DESK", "BOARD_LEVEL_REPAIR_TECH", "MECHANICAL_OVERHAUL_BAY", "SEAL_GASKET_RESTORER",
        "CALIBRATION_REPAIR_LAB", "FIELD_SWAP_TECHNICIAN", "WARRANTY_REFURB_STATION", "SPARE_PART_HARVESTER",
    )),
    ("F07", "SecondaryBuyers", "Pembeli Material Sekunder", (
        "EAF_SCRAP_PROCUREMENT", "SECONDARY_SMELTER_BUYER", "RECYCLED_RESIN_COMPOUNDER", "CULLET_FURNACE_BUYER",
        "RECYCLED_AGG_CONTRACTOR", "PULP_FIBER_MILL_BUYER", "RECLAIMED_WATER_OFFTAKER", "WASTE_HEAT_RECEIVER",
    )),
    ("F08", "CapacityOps", "Operator Kapasitas Pemulihan", (
        "BUFFER_SILO_CONTROLLER", "KILN_SLOT_SCHEDULER", "CLEANROOM_BAY_ALLOCATOR", "BATCH_QUEUE_BALANCER",
        "PEAK_SHAVING_DISPATCHER", "SHARED_PLANT_STEWARD", "IDLE_CAPACITY_BROKER", "THROUGHPUT_THROTTLE_OP",
    )),
    ("F09", "CircularDesign", "Perancang Produk Sirkular", (
        "MODULAR_JOINERY_ARCHITECT", "MONO_MATERIAL_SPECIFIER", "DISASSEMBLY_BLUEPRINT_LEAD", "TOXIC_ADDITIVE_ELIMINATOR",
        "STANDARD_FASTENER_DESIGNER", "REPAIRABILITY_SCORER", "PACKAGING_LIGHTWEIGHT_ENG", "CASCADE_LIFECYCLE_PLANNER",
    )),
    ("F10", "ReverseLogistics", "Logistik Balik & Armada", (
        "BACKHAUL_ROUTE_PLANNER", "CLOSED_LOOP_CARRIER", "PALLET_POOL_COORDINATOR", "CROSSDOCK_CONSOLIDATOR",
        "TEMPERATURE_CONTROL_HAULER", "INTERMODAL_RAIL_LINK", "RETURN_MANIFEST_DISPATCHER", "EMPTY_KM_MINIMIZER",
    )),
    ("F11", "Marketplace", "Marketplace Simbiosis", (
        "SPOT_EXCHANGE_MATCHER", "FORWARD_AUCTION_CLERK", "QUALITY_TIER_LISTING_MOD", "CROSS_ECO_SYMBIOSIS_BROKER",
        "URGENT_OFFLOAD_CLEARING", "SYNDICATE_LOT_BUNDLER", "PRICE_DISCOVERY_ENGINE", "COUNTERPARTY_VETTING_DESK",
    )),
    ("F12", "Contracting", "Kontrak & Tata Kelola Tukar", (
        "TAKEBACK_AGREEMENT_DRAFTER", "QUALITY_SLA_ARBITER", "CONTAM_PENALTY_CLERK", "VOLUME_COMMITMENT_STEWARD",
        "FORCE_MAJEURE_MEDIATOR", "ESCROW_RELEASE_AGENT", "MULTI_TIER_COVENANT_LEAD", "REJECTION_DISPUTE_PANEL",
    )),
    ("F13", "CircularFinance", "Keuangan & Insentif Sirkular", (
        "SECONDARY_SUBSIDY_DISBURSER", "DISPOSAL_FEE_COLLECTOR", "GREEN_WORKING_CAPITAL", "TIPPING_FEE_SETTLER",
        "BYPRODUCT_REVENUE_SPLITTER", "CAPEX_RECOVERY_UNDERWRITER", "QUALITY_BOND_INSURER", "PRICE_HEDGE_DESK",
    )),
    ("F14", "ProcessEnergy", "Energi Proses & Panas Buangan", (
        "STEAM_HEADER_OPERATOR", "ORC_TURBINE_CONTROLLER", "HEAT_PUMP_INTEGRATOR", "BIOGAS_CHP_DISPATCHER",
        "ELECTRIC_MELT_SCHEDULER", "THERMAL_STORAGE_KEEPER", "FLUE_GAS_RECUPERATOR", "OFFPEAK_POWER_COORDINATOR",
    )),
    ("F15", "ProcessWater", "Air Proses & Pemurnian", (
        "RO_MEMBRANE_OPERATOR", "CLOSED_COOLING_LOOP_OP", "GREYWATER_POLISHING_UNIT", "SLUDGE_THICKENER_TECH",
        "ZLD_EVAPORATOR_LEAD", "PH_NEUTRALIZATION_STATION", "CONDENSATE_RECOVERY_OP", "BRINE_MINERAL_EXTRACTOR",
    )),
    ("F16", "SafetyHazard", "Keselamatan & Penanganan B3", (
        "THERMAL_RUNAWAY_GUARD", "DUST_EXPLOSION_MITIGATOR", "ACID_LEACH_SAFETY_LEAD", "RADIATION_SCRAP_PORTAL",
        "FUME_SCRUBBER_MONITOR", "PPE_CONTAINMENT_OFFICER", "SPILL_RESPONSE_TEAM", "HAZARD_MANIFEST_VERIFIER",
    )),
    ("F17", "Compliance", "Kepatuhan & Regulasi Sintetis", (
        "EPR_QUOTA_CONTROLLER", "END_OF_WASTE_CERTIFIER", "TRANSBOUNDARY_PERMIT_CLERK", "LANDFILL_BAN_ENFORCER",
        "TRACEABILITY_TAG_AUDITOR", "CHAIN_OF_CUSTODY_REGISTRAR", "EMISSION_CAP_INSPECTOR", "SANDBOX_RULE_CUSTODIAN",
    )),
    ("F18", "MaterialAccounting", "Penghitungan & Neraca Material", (
        "MASS_BALANCE_LEDGER_KEEPER", "YIELD_LOSS_RECONCILER", "INVENTORY_BUFFER_AUDITOR", "REJECT_STREAM_BOOKKEEPER",
        "VIRGIN_DISPLACEMENT_COUNTER", "ALLOY_ELEMENT_TRACKER", "WATER_MASS_BALANCER", "CARBON_EQUIV_LEDGER",
    )),
    ("F19", "ImpactTelemetry", "Pengukuran Dampak Sintetis", (
        "SYNTHETIC_LCA_ESTIMATOR", "ENERGY_INTENSITY_METER", "WATER_FOOTPRINT_TRACKER", "LANDFILL_DIVERSION_SCORER",
        "TOXICITY_REDUCTION_INDEXER", "CASCADE_VALUE_ANALYST", "CIRCULARITY_RATIO_REPORTER", "BENCHMARK_DRIFT_MONITOR",
    )),
    ("F20", "Maintenance", "Pemeliharaan Aset Pemulihan", (
        "SHREDDER_BLADE_SERVICER", "FURNACE_REFRACTORY_CREW", "SENSOR_OPTICS_CALIBRATOR", "MEMBRANE_CLEANING_TEAM",
        "CONVEYOR_BELT_MECHANIC", "HEAT_EXCHANGER_DESCALER", "ROBOTIC_ARM_MAINTAINER", "PREVENTIVE_UPTIME_PLANNER",
    )),
    ("F21", "CoordAudit", "Koordinasi & Audit Simbiosis", (
        "SYMBIOSIS_HUB_COORDINATOR", "ALL_PAIRS_COVERAGE_AUDITOR", "DETERMINISM_HASH_VERIFIER", "BOTTLENECK_RESOLUTION_LEAD",
        "CRN_BENCHMARK_STEWARD", "EQUITY_SHARING_REVIEWER", "INCIDENT_POSTMORTEM_CHAIR", "MOTTAINAI_REPORT_CERTIFIER",
    )),
)


def _action_profile(fam_idx: int) -> Tuple[str, ...]:
    """Return allowed actions for a given role family."""
    base = ("OFFER_FLOW", "ASSESS_QUALITY", "NEGOTIATE_CONTRACT")
    if fam_idx in (0, 1, 2):
        return base + ("DISPATCH_LOT", "SEGREGATE_STREAM")
    if fam_idx in (3, 16, 17):
        return base + ("ISSUE_ASSAY", "REJECT_CONTAMINATED")
    if fam_idx in (4, 5, 6, 7):
        return base + ("PROCESS_RECOVER", "SUBSTITUTE_VIRGIN")
    if fam_idx in (8, 10, 14, 15, 20):
        return base + ("ALLOCATE_CAPACITY", "REROUTE_BACKHAUL")
    if fam_idx in (9, 11, 12, 13):
        return base + ("CLEAR_MARKET", "SETTLE_INCENTIVE")
    return base + ("AUDIT_BALANCE", "CERTIFY_LEDGER")


def build_roles_catalog() -> Tuple[RoleSpec, ...]:
    """Build exact 176 canonical roles (22 families x 8 roles) with unique jobdesks."""
    roles: List[RoleSpec] = []
    idx = 0
    for fam_idx, (fam_id, fam_name, fam_desc_id, role_names) in enumerate(ROLE_FAMILIES):
        assert len(role_names) == ROLES_PER_FAMILY
        for sub_idx, r_name in enumerate(role_names):
            role_id = f"RL{idx:03d}"
            cap_tier = 1 + ((fam_idx + sub_idx) % 5)
            auth_level = 1 + ((fam_idx * 3 + sub_idx) % 4)
            supply_bp = 7800 - (fam_idx * 180) + (sub_idx * 140)
            if fam_idx in (0, 1, 2, 4, 5, 6):
                supply_bp = min(9800, max(5200, supply_bp + 1600))
            else:
                supply_bp = min(9000, max(2500, supply_bp))
            demand_bp = 4200 + (fam_idx * 210) + (sub_idx * 110)
            if fam_idx in (4, 5, 6, 7, 14, 15):
                demand_bp = min(9800, max(5400, demand_bp + 1400))
            else:
                demand_bp = min(9200, max(2800, demand_bp))
            assay_bp = 7200 + ((fam_idx * 7 + sub_idx * 13) % 26) * 100
            jobdesk = (
                f"[{role_id}] {fam_desc_id} ({fam_name}) — sub-fungsi {r_name}: "
                f"mengelola alokasi kapasitas tingkat-{cap_tier}, otorisasi-{auth_level}, "
                f"dan evaluasi aliran material sekunder."
            )
            roles.append(
                RoleSpec(
                    role_id=role_id,
                    role_idx=idx,
                    family_id=fam_id,
                    family_idx=fam_idx,
                    family_name=fam_name,
                    role_name=r_name,
                    jobdesk=jobdesk,
                    capacity_tier=cap_tier,
                    auth_level=auth_level,
                    allowed_actions=_action_profile(fam_idx),
                    supply_weight_bp=supply_bp,
                    demand_weight_bp=demand_bp,
                    assay_precision_bp=assay_bp,
                )
            )
            idx += 1
    assert len(roles) == NUM_ROLES
    return tuple(roles)


def build_role_compat_matrix(roles: Tuple[RoleSpec, ...]) -> np.ndarray:
    """Precompute 176x176 role-to-role symbiosis compatibility (0..10000 bp)."""
    mat = np.zeros((NUM_ROLES, NUM_ROLES), dtype=np.int32)
    # Family synergy rules: upstream supply/collection/sorting -> processing/reman/buyers/utilities
    upstream = {0, 1, 2, 3, 4}
    transformers = {4, 5, 6, 7, 14, 15}
    enablers = {8, 9, 10, 11, 12, 13, 16, 17, 18, 19, 20, 21}

    for r_i in roles:
        for r_j in roles:
            fi, fj = r_i.family_idx, r_j.family_idx
            score = 5200
            if fi in upstream and fj in transformers:
                score += 2600
            elif fi in transformers and fj in transformers:
                score += 1900
            elif fi in enablers or fj in enablers:
                score += 1500
            elif fi == fj:
                score += 900
            if abs(r_i.capacity_tier - r_j.capacity_tier) <= 1:
                score += 650
            if (r_i.auth_level + r_j.auth_level) >= 5:
                score += 450
            mat[r_i.role_idx, r_j.role_idx] = min(9900, score)
    return mat


def role_family_summary(roles: Tuple[RoleSpec, ...]) -> Dict[str, int]:
    """Return count of roles per family."""
    counts: Dict[str, int] = {}
    for r in roles:
        counts[r.family_id] = counts.get(r.family_id, 0) + 1
    return counts
