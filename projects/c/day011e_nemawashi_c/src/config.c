#include "config.h"

const EcosystemConfig ECOSYSTEMS[NUM_ECOSYSTEMS] = {
    {0,  "E00_GRID_DISPATCH",     "GridDispatch",     "mw_reserve_slot",   "peak_align_ratio",   "reserve_margin_bp",    0.84, 9200, 280, 4200, 140, 260, 1750, 4200, 0x04081},
    {1,  "E01_PORT_BERTH",        "PortBerth",        "berth_crane_slot",  "berth_sync_eff",     "turnaround_delay_steps",0.82, 9050, 340, 3800, 165, 290, 1920, 3800, 0x20024},
    {2,  "E02_RAIL_CORRIDOR",     "RailCorridor",     "track_headway",     "slot_adherence_rate","headway_conflict_rate", 0.85, 9300, 250, 3400, 130, 210, 1580, 4000, 0x20012},
    {3,  "E03_WATER_BASIN",       "WaterBasin",       "sluice_allocation", "basin_balance_idx",  "spill_deficit_ratio",   0.86, 9400, 210, 4600, 105, 165, 1340, 5200, 0x00108},
    {4,  "E04_URBAN_TRANSIT",     "UrbanTransit",     "modal_transfer",    "transfer_sync_rate", "crowd_overflow_idx",    0.81, 8950, 390, 4100, 125, 195, 1460, 4400, 0x80084},
    {5,  "E05_COLD_FREIGHT",      "ColdFreight",      "reefer_dock_slot",  "dock_align_ratio",   "dwell_breach_rate",     0.79, 8750, 450, 2900, 185, 310, 2150, 3400, 0x00102},
    {6,  "E06_HOSPITAL_SURGE",    "HospitalSurge",    "icu_triage_route",  "triage_route_eff",   "bed_saturation_idx",    0.83, 9100, 310, 2400, 220, 240, 2400, 3100, 0x00880},
    {7,  "E07_TELECOM_BACKBONE",  "TelecomBackbone",  "fiber_reroute",     "reroute_align_rate", "packet_drop_proxy",     0.88, 9500, 180, 2100, 150, 140, 1620, 4900, 0x11040},
    {8,  "E08_AGRI_COOP",         "AgriCoop",         "harvest_silo_slot", "harvest_sync_rate",  "spoilage_risk_idx",     0.77, 8550, 510, 5200, 110, 175, 1290, 4600, 0x02028},
    {9,  "E09_FACTORY_SHIFT",     "FactoryShift",     "line_handoff_slot", "shift_handoff_eff",  "line_idle_ratio",       0.80, 8850, 420, 3600, 155, 250, 1810, 3900, 0x08005},
    {10, "E10_AVIATION_GATE",     "AviationGate",     "runway_gate_slot",  "gate_turn_sync",     "ground_hold_steps",     0.82, 9000, 360, 2700, 240, 340, 2550, 3200, 0x00094},
    {11, "E11_FIRE_RESCUE",       "FireRescue",       "incident_dispatch", "dispatch_unity_idx", "response_lag_steps",    0.87, 9350, 240, 2200, 195, 200, 2650, 3500, 0xA0040},
    {12, "E12_FIN_CLEARING",      "FinClearing",      "liquidity_window",  "settlement_sync_rate","intraday_stall_idx",   0.89, 9550, 160, 1800, 260, 120, 2200, 4800, 0x10080},
    {13, "E13_MUNICIPAL_WASTE",   "MunicipalWaste",   "transfer_haul",     "route_balance_eff",  "overflow_bin_ratio",    0.76, 8450, 480, 5800, 95,  185, 1190, 5100, 0x00110},
    {14, "E14_CAMPUS_MICROGRID",  "CampusMicrogrid",  "bess_hvac_dispatch","microgrid_self_sync","curtailment_ratio",     0.84, 9150, 290, 3900, 135, 155, 1480, 4300, 0x08081},
    {15, "E15_DISTRICT_HEATING",  "DistrictHeating",  "steam_valve_sync",  "thermal_loop_sync",  "pressure_drop_idx",     0.81, 8900, 350, 4300, 145, 225, 1690, 4500, 0x04009},
    {16, "E16_CLOUD_COMPUTE",     "CloudCompute",     "vm_patch_window",   "cluster_align_rate", "sla_jitter_idx",        0.87, 9450, 200, 2300, 175, 150, 1720, 5000, 0x01081},
    {17, "E17_DISASTER_LOGISTICS","DisasterLogistics","relief_convoy",     "convoy_sync_score",  "bottleneck_hold_rate",  0.78, 8650, 460, 4900, 210, 280, 2450, 3300, 0x00846},
    {18, "E18_CONSTRUCTION_SITE", "ConstructionSite", "crane_pour_window", "pour_window_sync",   "site_idle_ratio",       0.75, 8350, 520, 5500, 160, 270, 1740, 3700, 0x02014},
    {19, "E19_FESTIVAL_CROWD",    "FestivalCrowd",    "gate_crowd_flow",   "crowd_flow_sync",    "choke_risk_idx",        0.83, 9120, 300, 3500, 140, 180, 1890, 4100, 0x00850},
};

const DisruptionProfile DISRUPTIONS[NUM_DISRUPTION] = {
    {0, "DIS_0_Nominal",         0,    10000},
    {1, "DIS_1_MinorDelay",      300,  9700},
    {2, "DIS_2_ShiftMismatch",   550,  9400},
    {3, "DIS_3_CorridorPinch",   800,  9050},
    {4, "DIS_4_PeakCongestion",  1050, 8750},
    {5, "DIS_5_RelayOutage",     1300, 8450},
    {6, "DIS_6_WeatherHold",     1600, 8100},
    {7, "DIS_7_SurgeCascade",    1900, 7750},
    {8, "DIS_8_GridBrownout",    2200, 7400},
    {9, "DIS_9_CompoundCrisis",  2550, 7000},
};

const QualityRegime QUALITIES[NUM_QUALITY] = {
    {0, "QUAL_0_CrispBrief",     400,  10000},
    {1, "QUAL_1_ClearMandate",   800,  9750},
    {2, "QUAL_2_StandardA",      1250, 9450},
    {3, "QUAL_3_StandardB",      1750, 9100},
    {4, "QUAL_4_AmbiguousDraft", 2300, 8700},
    {5, "QUAL_5_DriftingSpec",   2900, 8250},
    {6, "QUAL_6_ContestedScope", 3550, 7800},
    {7, "QUAL_7_Fragmented",     4250, 7300},
    {8, "QUAL_8_SevereNoise",    5000, 6800},
};

const CostRegime COSTS[NUM_COST] = {
    {0, "COST_0_Low",       7800},
    {1, "COST_1_ModLow",    9000},
    {2, "COST_2_Baseline",  10000},
    {3, "COST_3_Elevated",  11800},
    {4, "COST_4_Surge",     14000},
};

const CapacityRegime CAPACITIES[NUM_CAP] = {
    {0, "CAP_0_Tight",      6800},
    {1, "CAP_1_Nominal",    8600},
    {2, "CAP_2_Buffered",   10400},
    {3, "CAP_3_Elastic",    12200},
};

const ContractRule CONTRACTS[NUM_CONTRACT] = {
    {0, "CONT_0_AdHoc",          260, 9250},
    {1, "CONT_1_BilateralSLA",   190, 9700},
    {2, "CONT_2_MultiPartyPact", 125, 10200},
    {3, "CONT_3_PreAlignedCompact", 75, 10750},
};

const PolicyConfig POLICIES[NUM_POLICY] = {
    {0, "POL_0_NoIntervention",  "Kontrol tanpa intervensi",          0,  0,  0,    0,    0,    0,    0,   0},
    {1, "POL_1_AlignIncentive",  "Insentif penyelarasan awal",        28, 0,  160,  260,  220,  180,  180, 1100},
    {2, "POL_2_EscalationFee",   "Biaya eskalasi keterlambatan",      0,  44, 280,  340,  160,  120,  240, 900},
    {3, "POL_3_PreCommitPact",   "Pakta komitmen pra-keputusan",      14, 16, 420,  480,  340,  620,  440, 1400},
    {4, "POL_4_ClarityGate",     "Gerbang kejelasan spesifikasi",     10, 14, 1100, 420,  240,  320,  520, 1550},
    {5, "POL_5_OpenClearingHub", "Hub kliring lintas-sektor terbuka", 12, 12, 260,  920,  460,  540,  320, 1300},
    {6, "POL_6_SlaGuarantee",    "Jaminan kepatuhan SLA",             18, 20, 1280, 540,  360,  480,  580, 1850},
    {7, "POL_7_CapacityPooling", "Koordinasi cadangan kapasitas",     15, 16, 340,  580,  1220, 440,  360, 1700},
    {8, "POL_8_BalancedNemawashi","Paket Nemawashi seimbang",         24, 30, 1020, 840,  920,  720,  640, 2250},
};

const CriterionSpec CRITERIA_SPECS[NUM_CRITERIA] = {
    {"C01_ExactDimensions",   "680 entities, 220 roles, 20 ecosystems, 420 steps, 64,800 scenarios", "exact match"},
    {"C02_RoleCoverage",      "All 220 roles used >=3x with unique jobdesks; 1 role & 1 eco/entity", "unused=0, min>=3"},
    {"C03_AllPairsCoverage",  "Every scenario covers 461,720 directed pairs, missing=0, self=0", "64800/64800"},
    {"C04_ReferenceTrace",    "Reference trace has all 461,720 unique pairs with valid steps", "461720 unique"},
    {"C05_FlowConservation",  "Exact integer flow ledger (in == reused+recovered+rejected+lost+stored)", "max_res=0"},
    {"C06_FiniteBounds",      "All scenario metrics are finite and within physical/model bounds", "non_finite=0"},
    {"C07_HandFixtures",      "Hand-calculated compatibility, rejection, yield, conversion fixtures pass", "60/60 match"},
    {"C08_EcosystemDistinct", "All 20 ecosystem benchmarks are substantively distinct", ">=12 distinct"},
    {"C09_DeterminismParity", "Two full runs and worker counts 1/2/4/8 produce identical hashes", "all hashes equal"},
    {"C10_OutputVolumes",     ">=64,800 scenario rows, >=4,320 valid XML SVGs <=15KB, >=70k manifest", "all >= target"},
    {"C11_NoConstantColumns", "Zero constant columns in scenarios_all.csv", "const_cols=0"},
    {"C12_AntiVacuous",       "vacuous_flags empty or explained; no always-0/1 degenerate flags", "flags=0"},
    {"C13_NegativeControls",  "Negative controls fail as expected (zero-cap, high-contam, mismatch)", "all neg fail"},
    {"C14_ArchiveParity",     "scenarios_all.csv.gz and svgs_all.tar.gz pass bit-exact verify", "verify OK"},
    {"C15_SyntheticScope",    "All outputs strictly scoped to synthetic Nemawashi coordination model", "disclaimer present"},
};
