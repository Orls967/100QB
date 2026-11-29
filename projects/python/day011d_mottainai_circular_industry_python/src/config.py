"""Global constants, factorial dimensions, ecosystem specs, and criteria for day011d."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Tuple

PROJECT_ID = "day011d_mottainai_circular_industry_python"
PROJECT_TITLE = "Mottainai: Manajemen Simbiosis Industri Sirkular"
SESSION_DAY = 11
SESSION_LETTER = "d"

# Core upscale targets (> +25% over day011c)
NUM_ENTITIES = 544
ENTITIES_PER_ECOSYSTEM = 34
NUM_ECOSYSTEMS = 16
NUM_ROLE_FAMILIES = 22
ROLES_PER_FAMILY = 8
NUM_ROLES = NUM_ROLE_FAMILIES * ROLES_PER_FAMILY  # 176
MIN_ENTITIES_PER_ROLE = 3

NUM_STEPS = 336
EXPECTED_DIRECTED_PAIRS = NUM_ENTITIES * (NUM_ENTITIES - 1)  # 295,392
NUM_STAGES = 88

# Factorial grid: 8 * 9 * 5 * 4 * 4 * 9 = 51,840
NUM_DISRUPTION = 8
NUM_QUALITY_REGIME = 9
NUM_VIRGIN_PRICE = 5
NUM_RLOG_CAP = 4
NUM_CONTRACT_RULE = 4
NUM_POLICIES = 9
TOTAL_SCENARIOS = (
    NUM_DISRUPTION
    * NUM_QUALITY_REGIME
    * NUM_VIRGIN_PRICE
    * NUM_RLOG_CAP
    * NUM_CONTRACT_RULE
    * NUM_POLICIES
)  # 51,840

# Small mode & sentinel counts
SMALL_SCENARIOS = 144
NUM_SENTINELS = 48
SENTINEL_REPS = 16

# Output minimums
MIN_SCENARIO_CSVS = 51_840
MIN_SVGS = 3_456
MAX_SVG_BYTES = 15_360
MIN_TOTAL_FILES = 56_000
MIN_EFFECTIVE_LINES = 7_000

# Fixed-point scale for exact integer material accounting (1 unit = 1 kg)
MASS_UNIT_NAME = "kg_eq"
BALANCE_TOLERANCE = 1e-6

MASTER_SEED = 0x4D4F545441494E41  # "MOTTAINA"


@dataclass(frozen=True)
class EcosystemConfig:
    """Static configuration and process parameters for one circular ecosystem."""

    eco_id: int
    code: str
    name: str
    material_category: str
    primary_metric: str
    secondary_metric: str
    benchmark_recovery_target: float
    benchmark_virgin_sub_target: float
    base_yield_bp: int          # basis points (0..10000)
    base_degrade_bp: int        # quality degradation per transfer (bp)
    base_reject_thresh_ppm: int # max contamination tolerance (ppm)
    base_process_cost_per_t: int
    base_emission_kg_per_t: int
    virgin_emission_kg_per_t: int
    capacity_base_t: int
    cross_eco_synergy_mask: int # 16-bit mask of synergistic partner ecosystems


ECOSYSTEMS: Tuple[EcosystemConfig, ...] = (
    EcosystemConfig(0, "E0_STEEL_LOOP", "SteelLoop", "ferrous_scrap", "melt_quality_index", "scrap_recovery_rate", 0.84, 0.72, 9150, 320, 4500, 145, 280, 1850, 4200, 0b1000100010000011),
    EcosystemConfig(1, "E1_ALU_CYCLE", "AluCycle", "aluminum_alloy", "remelt_efficiency", "alloy_purity_score", 0.86, 0.76, 9250, 410, 3200, 175, 220, 2400, 3600, 0b1000000010000011),
    EcosystemConfig(2, "E2_GLASS_RETURN", "GlassReturn", "cullet_glass", "cullet_reuse_rate", "cullet_contam_ppm", 0.81, 0.68, 8950, 260, 2200, 110, 190, 920, 3900, 0b1000100000000100),
    EcosystemConfig(3, "E3_POLYMER_SORT", "PolymerSort", "mixed_polymer", "polymer_sort_yield", "resin_quality_loss", 0.72, 0.58, 8100, 680, 3800, 195, 310, 1620, 3400, 0b0000100000101000),
    EcosystemConfig(4, "E4_TEXTILE_FIBER", "TextileFiber", "recovered_fiber", "fiber_recovery_rate", "fiber_length_retention", 0.69, 0.54, 7850, 740, 4100, 165, 245, 1480, 3100, 0b0000101000010000),
    EcosystemConfig(5, "E5_BATTERY_LOOP", "BatteryLoop", "battery_cells", "cathode_recovery_rate", "cell_repurpose_ratio", 0.78, 0.64, 8650, 520, 2500, 340, 390, 2950, 2600, 0b0110000001100011),
    EcosystemConfig(6, "E6_EWASTE_HARVEST", "EwasteHarvest", "electronic_pcb", "pcb_harvest_yield", "hazard_reject_rate", 0.75, 0.61, 8350, 590, 2800, 310, 360, 2780, 2750, 0b0110000001100011),
    EcosystemConfig(7, "E7_BUILD_MINERALS", "BuildMinerals", "mineral_aggregate", "recycled_agg_ratio", "virgin_mineral_saved", 0.88, 0.79, 9400, 190, 8500, 75, 120, 640, 6200, 0b1000000110000101),
    EcosystemConfig(8, "E8_TIMBER_CASCADE", "TimberCascade", "cascaded_timber", "cascade_tier_depth", "timber_reuse_rate", 0.80, 0.66, 8750, 440, 5200, 95, 135, 780, 4400, 0b1000101100000000),
    EcosystemConfig(9, "E9_BIO_CYCLE", "BioCycle", "organic_biomass", "biogas_yield_index", "nutrient_recovery_rate", 0.77, 0.62, 8500, 490, 6500, 105, 150, 890, 4800, 0b0001011000000000),
    EcosystemConfig(10, "E10_WATER_REUSE", "WaterReuse", "process_water", "water_reuse_ratio", "purification_util", 0.89, 0.81, 9500, 180, 1800, 65, 95, 520, 7000, 0b0001011000111111),
    EcosystemConfig(11, "E11_PACK_RETURN", "PackReturn", "reusable_packaging", "pack_cycle_count", "pack_loss_rate", 0.85, 0.73, 9100, 290, 4800, 85, 110, 760, 5100, 0b0100100100011100),
    EcosystemConfig(12, "E12_WASTE_HEAT_EXCHANGE", "WasteHeatExchange", "thermal_steam_gj", "heat_match_eff", "thermal_recovery_gj", 0.74, 0.60, 8250, 610, 3500, 125, 140, 1180, 5500, 0b0001010000001111),
    EcosystemConfig(13, "E13_CRITICAL_MINERALS", "CriticalMinerals", "rare_earth_concentrate", "ree_recovery_rate", "process_loss_ratio", 0.71, 0.57, 7950, 650, 1500, 420, 450, 3850, 2100, 0b0110000001100011),
    EcosystemConfig(14, "E14_REPAIR_MARKET", "RepairMarket", "repairable_assemblies", "repair_match_rate", "product_life_ext", 0.82, 0.70, 8900, 310, 3600, 185, 160, 1540, 3300, 0b0100100001110010),
    EcosystemConfig(15, "E15_DEMOLITION_EXCHANGE", "DemolitionExchange", "structural_components", "selective_decon_yield", "struct_reuse_ratio", 0.83, 0.71, 9000, 280, 6000, 130, 175, 1320, 4900, 0b1000000110000101),
)


DISRUPTION_PROFILES: Tuple[Tuple[str, int, int], ...] = (
    ("DIS_0_Baseline", 0, 10000),
    ("DIS_1_MildSupplyDip", 350, 9650),
    ("DIS_2_TransportDelay", 650, 9300),
    ("DIS_3_SortFacilityOutage", 950, 8900),
    ("DIS_4_SeasonalSpike", 1200, 9200),
    ("DIS_5_ContamWave", 1550, 8600),
    ("DIS_6_EnergyCurtailment", 1850, 8350),
    ("DIS_7_CompoundShock", 2300, 7900),
)

QUALITY_REGIMES: Tuple[Tuple[str, int, int], ...] = (
    ("QUAL_0_UltraClean", 450, 10000),
    ("QUAL_1_HighGrade", 850, 9750),
    ("QUAL_2_StandardA", 1300, 9450),
    ("QUAL_3_StandardB", 1850, 9100),
    ("QUAL_4_MixedStream", 2450, 8700),
    ("QUAL_5_Degraded", 3100, 8250),
    ("QUAL_6_HighContam", 3850, 7750),
    ("QUAL_7_VolatileBatch", 4600, 7250),
    ("QUAL_8_SevereImpurity", 5400, 6750),
)

VIRGIN_PRICE_REGIMES: Tuple[Tuple[str, int], ...] = (
    ("VPR_0_Low", 7500),
    ("VPR_1_ModerateLow", 9000),
    ("VPR_2_Baseline", 10000),
    ("VPR_3_High", 12000),
    ("VPR_4_Spike", 14500),
)

RLOG_CAPACITIES: Tuple[Tuple[str, int], ...] = (
    ("RLOG_0_Constrained", 7200),
    ("RLOG_1_Standard", 9000),
    ("RLOG_2_Expanded", 10800),
    ("RLOG_3_HighFlex", 12500),
)

CONTRACT_RULES: Tuple[Tuple[str, int, int], ...] = (
    ("CONT_0_SpotRigid", 280, 9200),
    ("CONT_1_BilateralFixed", 200, 9700),
    ("CONT_2_MultiTierFlex", 135, 10200),
    ("CONT_3_SmartClearing", 85, 10750),
)

POLICIES: Tuple[Tuple[str, str], ...] = (
    ("POL_0_NoIncentive", "Kontrol tanpa insentif"),
    ("POL_1_SecondarySubsidy", "Subsidi pemakaian material sekunder"),
    ("POL_2_DisposalFee", "Biaya pembuangan sintetis"),
    ("POL_3_TakeBackContract", "Kontrak take-back"),
    ("POL_4_QualityPriority", "Prioritas mutu"),
    ("POL_5_OpenMarketplace", "Marketplace terbuka"),
    ("POL_6_QualityGuarantee", "Jaminan mutu"),
    ("POL_7_CapacityCoord", "Koordinasi kapasitas"),
    ("POL_8_BalancedPackage", "Paket seimbang"),
)

APRIORI_CRITERIA: Tuple[Tuple[str, str], ...] = (
    ("C01_ExactDimensions", "544 entities, 176 roles, 16 ecosystems, 336 steps, 51,840 scenarios"),
    ("C02_RoleCoverage", "All 176 roles used >=3 times with unique jobdesks; 1 role & 1 ecosystem per entity"),
    ("C03_AllPairsCoverage", "Every scenario covers 295,392 directed pairs with missing_pairs=0 and self_pairs=0"),
    ("C04_ReferenceTrace", "Reference trace contains all 295,392 unique directed pairs with valid steps"),
    ("C05_MaterialBalance", "Exact integer material conservation (in == reused+recovered+rejected+lost+stored)"),
    ("C06_FiniteBounds", "All quantities, quality, capacity, costs, and metrics are finite and bounded"),
    ("C07_HandFixtures", "Hand-calculated compatibility, rejection, yield, and conversion fixtures match"),
    ("C08_EcosystemDistinct", "All 16 ecosystem benchmarks are substantively distinct and non-constant"),
    ("C09_DeterminismParity", "Two full runs and worker counts 1/2/4/8 produce identical hashes"),
    ("C10_OutputVolumes", ">=51,840 CSVs, >=3,456 valid XML SVGs <=15 KB, >=56,000 total files"),
    ("C11_AntiVacuous", "vacuous_flags is empty or every flag is explicitly explained"),
    ("C12_SyntheticScope", "All outputs strictly scoped to synthetic industrial symbiosis model"),
)
