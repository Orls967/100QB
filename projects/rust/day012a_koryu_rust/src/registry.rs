//! Synthetic Koryu registry: 32 sector ecosystems, 352 canonical roles (32x11),
//! 1,088 organizations, 10 disruptions, 9 proficiency/decay regimes, 5 cost/cap/contract
//! regimes, 9 policies, and 24 a priori criteria.

use crate::rng::{derive_entity_seed, Xoshiro256};

pub const MASTER_SEED: u64 = 0x4B4F_5259_5530_3132; // "KORYU012"
pub const NUM_ENTITIES: usize = 1088;
pub const NUM_FAMILIES: usize = 32;
pub const ROLES_PER_FAMILY: usize = 11;
pub const NUM_ROLES: usize = NUM_FAMILIES * ROLES_PER_FAMILY; // 352
pub const NUM_ECOSYSTEMS: usize = 32;
pub const ENTITIES_PER_ECO: usize = 34;
pub const NUM_STEPS: usize = 660;
pub const NUM_STAGES: usize = 175;
pub const EXPECTED_DIRECTED_PAIRS: usize = NUM_ENTITIES * (NUM_ENTITIES - 1); // 1,182,656

pub const NUM_DISRUPTION: usize = 10;
pub const NUM_REGIME: usize = 9;
pub const NUM_COST: usize = 5;
pub const NUM_CAP: usize = 5;
pub const NUM_CONTRACT: usize = 5;
pub const NUM_POLICY: usize = 9;
pub const TOTAL_SCENARIOS: usize =
    NUM_DISRUPTION * NUM_REGIME * NUM_COST * NUM_CAP * NUM_CONTRACT * NUM_POLICY; // 101,250
pub const SMALL_SCENARIOS: usize = 128;

pub const NUM_SENTINELS: usize = 48;
pub const SENTINEL_REPS: usize = 16;
pub const NUM_CRITERIA: usize = 24;

// Baseline 11f actuals from outputs/day011f/results.json for C24 upscale proof.
pub const DAY011F_ENTITIES: usize = 850;
pub const DAY011F_ROLES: usize = 275;
pub const DAY011F_ECOSYSTEMS: usize = 25;
pub const DAY011F_SCENARIOS: usize = 81_000;
pub const DAY011F_PAIRS: usize = 721_650;
pub const DAY011F_STEPS: usize = 525;
pub const DAY011F_STAGES: usize = 138;
pub const DAY011F_CRITERIA: usize = 19;
pub const DAY011F_SVGS: usize = 5_564;
pub const DAY011F_MANIFEST: usize = 87_965;
pub const DAY011F_LOGICAL_LINES: usize = 2_354;

pub const TARGET_SVGS: usize = 6_960; // >= ceil(5564 * 1.25) = 6955
pub const TARGET_MANIFEST: usize = 109_957; // >= ceil(87965 * 1.25) = 109957
pub const TARGET_LOGICAL_LINES: usize = 2_943; // >= ceil(2354 * 1.25) = 2943

#[derive(Clone, Copy, Debug)]
pub struct EcosystemSpec {
    pub id: usize,
    pub code: &'static str,
    pub name: &'static str,
    pub base_prof_bp: i32,  // base proficiency yield (basis points, 0..10000)
    pub base_decay_bp: i32, // skill decay penalty per transfer (bp)
    pub reject_thresh_ppm: i32, // max tolerable obsolescence/mismatch (ppm)
    pub base_seat_cap: i32, // base training/placement seat capacity (competency-hours)
    pub base_trans_cost: i32, // base transition cost per batch
    pub overtime_risk_bp: i32, // synthetic overtime/productivity risk weight
    pub synergy_mask: u32,  // 32-bit cross-sector transfer synergy bitmask
    pub ctrl_benchmark: f64, // deterministic control benchmark target
}

pub const ECOSYSTEMS: [EcosystemSpec; NUM_ECOSYSTEMS] = [
    EcosystemSpec {
        id: 0,
        code: "E00_Agriculture",
        name: "Agriculture",
        base_prof_bp: 7400,
        base_decay_bp: 420,
        reject_thresh_ppm: 2600,
        base_seat_cap: 520,
        base_trans_cost: 68,
        overtime_risk_bp: 18,
        synergy_mask: 0x0003_000E,
        ctrl_benchmark: 0.255,
    },
    EcosystemSpec {
        id: 1,
        code: "E01_FoodProcessing",
        name: "FoodProcessing",
        base_prof_bp: 7650,
        base_decay_bp: 390,
        reject_thresh_ppm: 2500,
        base_seat_cap: 560,
        base_trans_cost: 64,
        overtime_risk_bp: 17,
        synergy_mask: 0x0002_0107,
        ctrl_benchmark: 0.270,
    },
    EcosystemSpec {
        id: 2,
        code: "E02_Fisheries",
        name: "Fisheries",
        base_prof_bp: 7250,
        base_decay_bp: 460,
        reject_thresh_ppm: 2450,
        base_seat_cap: 490,
        base_trans_cost: 72,
        overtime_risk_bp: 21,
        synergy_mask: 0x0008_0003,
        ctrl_benchmark: 0.242,
    },
    EcosystemSpec {
        id: 3,
        code: "E03_Forestry",
        name: "Forestry",
        base_prof_bp: 7300,
        base_decay_bp: 440,
        reject_thresh_ppm: 2550,
        base_seat_cap: 500,
        base_trans_cost: 70,
        overtime_risk_bp: 19,
        synergy_mask: 0x0000_0089,
        ctrl_benchmark: 0.248,
    },
    EcosystemSpec {
        id: 4,
        code: "E04_Mining",
        name: "Mining",
        base_prof_bp: 7100,
        base_decay_bp: 510,
        reject_thresh_ppm: 2250,
        base_seat_cap: 460,
        base_trans_cost: 84,
        overtime_risk_bp: 26,
        synergy_mask: 0x0000_01B0,
        ctrl_benchmark: 0.228,
    },
    EcosystemSpec {
        id: 5,
        code: "E05_EnergyUtilities",
        name: "EnergyUtilities",
        base_prof_bp: 7850,
        base_decay_bp: 480,
        reject_thresh_ppm: 2100,
        base_seat_cap: 540,
        base_trans_cost: 82,
        overtime_risk_bp: 24,
        synergy_mask: 0x0001_0260,
        ctrl_benchmark: 0.265,
    },
    EcosystemSpec {
        id: 6,
        code: "E06_WaterSanitation",
        name: "WaterSanitation",
        base_prof_bp: 7700,
        base_decay_bp: 430,
        reject_thresh_ppm: 2300,
        base_seat_cap: 530,
        base_trans_cost: 74,
        overtime_risk_bp: 20,
        synergy_mask: 0x0080_00A0,
        ctrl_benchmark: 0.260,
    },
    EcosystemSpec {
        id: 7,
        code: "E07_Construction",
        name: "Construction",
        base_prof_bp: 7500,
        base_decay_bp: 470,
        reject_thresh_ppm: 2400,
        base_seat_cap: 580,
        base_trans_cost: 76,
        overtime_risk_bp: 23,
        synergy_mask: 0x0002_0350,
        ctrl_benchmark: 0.252,
    },
    EcosystemSpec {
        id: 8,
        code: "E08_Manufacturing",
        name: "Manufacturing",
        base_prof_bp: 8050,
        base_decay_bp: 410,
        reject_thresh_ppm: 2350,
        base_seat_cap: 620,
        base_trans_cost: 66,
        overtime_risk_bp: 19,
        synergy_mask: 0x0002_1E00,
        ctrl_benchmark: 0.285,
    },
    EcosystemSpec {
        id: 9,
        code: "E09_Automotive",
        name: "Automotive",
        base_prof_bp: 8150,
        base_decay_bp: 450,
        reject_thresh_ppm: 2200,
        base_seat_cap: 600,
        base_trans_cost: 75,
        overtime_risk_bp: 20,
        synergy_mask: 0x0002_1500,
        ctrl_benchmark: 0.282,
    },
    EcosystemSpec {
        id: 10,
        code: "E10_Aerospace",
        name: "Aerospace",
        base_prof_bp: 8450,
        base_decay_bp: 560,
        reject_thresh_ppm: 1850,
        base_seat_cap: 440,
        base_trans_cost: 98,
        overtime_risk_bp: 28,
        synergy_mask: 0x0004_3200,
        ctrl_benchmark: 0.245,
    },
    EcosystemSpec {
        id: 11,
        code: "E11_Shipbuilding",
        name: "Shipbuilding",
        base_prof_bp: 7900,
        base_decay_bp: 490,
        reject_thresh_ppm: 2150,
        base_seat_cap: 480,
        base_trans_cost: 88,
        overtime_risk_bp: 25,
        synergy_mask: 0x0008_0580,
        ctrl_benchmark: 0.250,
    },
    EcosystemSpec {
        id: 12,
        code: "E12_Electronics",
        name: "Electronics",
        base_prof_bp: 8300,
        base_decay_bp: 540,
        reject_thresh_ppm: 2050,
        base_seat_cap: 570,
        base_trans_cost: 78,
        overtime_risk_bp: 22,
        synergy_mask: 0x0001_6300,
        ctrl_benchmark: 0.278,
    },
    EcosystemSpec {
        id: 13,
        code: "E13_SoftwareEngineering",
        name: "SoftwareEngineering",
        base_prof_bp: 8700,
        base_decay_bp: 620,
        reject_thresh_ppm: 2250,
        base_seat_cap: 650,
        base_trans_cost: 62,
        overtime_risk_bp: 18,
        synergy_mask: 0x4601_D000,
        ctrl_benchmark: 0.315,
    },
    EcosystemSpec {
        id: 14,
        code: "E14_DataScience",
        name: "DataScience",
        base_prof_bp: 8650,
        base_decay_bp: 640,
        reject_thresh_ppm: 2150,
        base_seat_cap: 590,
        base_trans_cost: 65,
        overtime_risk_bp: 19,
        synergy_mask: 0x4200_E000,
        ctrl_benchmark: 0.308,
    },
    EcosystemSpec {
        id: 15,
        code: "E15_Cybersecurity",
        name: "Cybersecurity",
        base_prof_bp: 8600,
        base_decay_bp: 660,
        reject_thresh_ppm: 1950,
        base_seat_cap: 510,
        base_trans_cost: 86,
        overtime_risk_bp: 27,
        synergy_mask: 0x1A01_6000,
        ctrl_benchmark: 0.275,
    },
    EcosystemSpec {
        id: 16,
        code: "E16_Telecom",
        name: "Telecom",
        base_prof_bp: 8200,
        base_decay_bp: 530,
        reject_thresh_ppm: 2200,
        base_seat_cap: 560,
        base_trans_cost: 72,
        overtime_risk_bp: 21,
        synergy_mask: 0x0006_B000,
        ctrl_benchmark: 0.280,
    },
    EcosystemSpec {
        id: 17,
        code: "E17_Logistics",
        name: "Logistics",
        base_prof_bp: 7750,
        base_decay_bp: 380,
        reject_thresh_ppm: 2650,
        base_seat_cap: 640,
        base_trans_cost: 58,
        overtime_risk_bp: 16,
        synergy_mask: 0x001C_0100,
        ctrl_benchmark: 0.295,
    },
    EcosystemSpec {
        id: 18,
        code: "E18_Aviation",
        name: "Aviation",
        base_prof_bp: 8350,
        base_decay_bp: 550,
        reject_thresh_ppm: 1900,
        base_seat_cap: 450,
        base_trans_cost: 96,
        overtime_risk_bp: 29,
        synergy_mask: 0x800A_0400,
        ctrl_benchmark: 0.244,
    },
    EcosystemSpec {
        id: 19,
        code: "E19_Maritime",
        name: "Maritime",
        base_prof_bp: 7600,
        base_decay_bp: 450,
        reject_thresh_ppm: 2350,
        base_seat_cap: 500,
        base_trans_cost: 80,
        overtime_risk_bp: 23,
        synergy_mask: 0x0006_0804,
        ctrl_benchmark: 0.256,
    },
    EcosystemSpec {
        id: 20,
        code: "E20_Retail",
        name: "Retail",
        base_prof_bp: 7450,
        base_decay_bp: 340,
        reject_thresh_ppm: 2800,
        base_seat_cap: 680,
        base_trans_cost: 52,
        overtime_risk_bp: 14,
        synergy_mask: 0x0022_0002,
        ctrl_benchmark: 0.298,
    },
    EcosystemSpec {
        id: 21,
        code: "E21_Hospitality",
        name: "Hospitality",
        base_prof_bp: 7350,
        base_decay_bp: 360,
        reject_thresh_ppm: 2750,
        base_seat_cap: 660,
        base_trans_cost: 54,
        overtime_risk_bp: 15,
        synergy_mask: 0x0010_0002,
        ctrl_benchmark: 0.288,
    },
    EcosystemSpec {
        id: 22,
        code: "E22_Healthcare",
        name: "Healthcare",
        base_prof_bp: 8550,
        base_decay_bp: 520,
        reject_thresh_ppm: 1800,
        base_seat_cap: 470,
        base_trans_cost: 92,
        overtime_risk_bp: 30,
        synergy_mask: 0xC180_0000,
        ctrl_benchmark: 0.240,
    },
    EcosystemSpec {
        id: 23,
        code: "E23_PublicHealthSupport",
        name: "PublicHealthSupport",
        base_prof_bp: 8100,
        base_decay_bp: 440,
        reject_thresh_ppm: 2150,
        base_seat_cap: 540,
        base_trans_cost: 70,
        overtime_risk_bp: 24,
        synergy_mask: 0x9140_0000,
        ctrl_benchmark: 0.268,
    },
    EcosystemSpec {
        id: 24,
        code: "E24_Education",
        name: "Education",
        base_prof_bp: 8250,
        base_decay_bp: 370,
        reject_thresh_ppm: 2600,
        base_seat_cap: 630,
        base_trans_cost: 56,
        overtime_risk_bp: 15,
        synergy_mask: 0x6000_6000,
        ctrl_benchmark: 0.305,
    },
    EcosystemSpec {
        id: 25,
        code: "E25_Finance",
        name: "Finance",
        base_prof_bp: 8400,
        base_decay_bp: 480,
        reject_thresh_ppm: 2250,
        base_seat_cap: 580,
        base_trans_cost: 74,
        overtime_risk_bp: 20,
        synergy_mask: 0x0C00_C000,
        ctrl_benchmark: 0.284,
    },
    EcosystemSpec {
        id: 26,
        code: "E26_Insurance",
        name: "Insurance",
        base_prof_bp: 8200,
        base_decay_bp: 460,
        reject_thresh_ppm: 2300,
        base_seat_cap: 560,
        base_trans_cost: 72,
        overtime_risk_bp: 19,
        synergy_mask: 0x0A00_4000,
        ctrl_benchmark: 0.279,
    },
    EcosystemSpec {
        id: 27,
        code: "E27_LegalCompliance",
        name: "LegalCompliance",
        base_prof_bp: 8300,
        base_decay_bp: 430,
        reject_thresh_ppm: 2100,
        base_seat_cap: 510,
        base_trans_cost: 82,
        overtime_risk_bp: 21,
        synergy_mask: 0x1600_8000,
        ctrl_benchmark: 0.266,
    },
    EcosystemSpec {
        id: 28,
        code: "E28_PublicAdministration",
        name: "PublicAdministration",
        base_prof_bp: 7800,
        base_decay_bp: 390,
        reject_thresh_ppm: 2450,
        base_seat_cap: 590,
        base_trans_cost: 64,
        overtime_risk_bp: 18,
        synergy_mask: 0x8980_0000,
        ctrl_benchmark: 0.274,
    },
    EcosystemSpec {
        id: 29,
        code: "E29_CreativeMedia",
        name: "CreativeMedia",
        base_prof_bp: 7950,
        base_decay_bp: 500,
        reject_thresh_ppm: 2550,
        base_seat_cap: 610,
        base_trans_cost: 60,
        overtime_risk_bp: 17,
        synergy_mask: 0x2110_2000,
        ctrl_benchmark: 0.292,
    },
    EcosystemSpec {
        id: 30,
        code: "E30_ResearchLabs",
        name: "ResearchLabs",
        base_prof_bp: 8800,
        base_decay_bp: 580,
        reject_thresh_ppm: 2050,
        base_seat_cap: 490,
        base_trans_cost: 88,
        overtime_risk_bp: 23,
        synergy_mask: 0x0540_7000,
        ctrl_benchmark: 0.289,
    },
    EcosystemSpec {
        id: 31,
        code: "E31_EmergencyServices",
        name: "EmergencyServices",
        base_prof_bp: 8150,
        base_decay_bp: 490,
        reject_thresh_ppm: 1850,
        base_seat_cap: 470,
        base_trans_cost: 90,
        overtime_risk_bp: 31,
        synergy_mask: 0x10C4_0000,
        ctrl_benchmark: 0.246,
    },
];

#[derive(Clone, Copy, Debug)]
pub struct DisruptionSpec {
    pub id: usize,
    pub code: &'static str,
    pub offer_drop_bp: i32,
    pub cap_bp: i32,
}

pub const DISRUPTIONS: [DisruptionSpec; NUM_DISRUPTION] = [
    DisruptionSpec {
        id: 0,
        code: "DIS_0_BaselineCalm",
        offer_drop_bp: 0,
        cap_bp: 10000,
    },
    DisruptionSpec {
        id: 1,
        code: "DIS_1_AutomationWave",
        offer_drop_bp: 800,
        cap_bp: 9200,
    },
    DisruptionSpec {
        id: 2,
        code: "DIS_2_SyntheticRecession",
        offer_drop_bp: 1600,
        cap_bp: 8400,
    },
    DisruptionSpec {
        id: 3,
        code: "DIS_3_DemandSurge",
        offer_drop_bp: 400,
        cap_bp: 7800,
    },
    DisruptionSpec {
        id: 4,
        code: "DIS_4_LaborMigration",
        offer_drop_bp: 1200,
        cap_bp: 8800,
    },
    DisruptionSpec {
        id: 5,
        code: "DIS_5_SectorStrike",
        offer_drop_bp: 2200,
        cap_bp: 7200,
    },
    DisruptionSpec {
        id: 6,
        code: "DIS_6_HealthShock",
        offer_drop_bp: 1900,
        cap_bp: 7600,
    },
    DisruptionSpec {
        id: 7,
        code: "DIS_7_BudgetCut",
        offer_drop_bp: 1100,
        cap_bp: 6900,
    },
    DisruptionSpec {
        id: 8,
        code: "DIS_8_RegionalDisaster",
        offer_drop_bp: 2500,
        cap_bp: 6500,
    },
    DisruptionSpec {
        id: 9,
        code: "DIS_9_TrainerShortageCombined",
        offer_drop_bp: 2900,
        cap_bp: 5800,
    },
];

#[derive(Clone, Copy, Debug)]
pub struct RegimeSpec {
    pub id: usize,
    pub code: &'static str,
    pub decay_add_ppm: i32,
    pub prof_bp: i32,
}

pub const REGIMES: [RegimeSpec; NUM_REGIME] = [
    RegimeSpec {
        id: 0,
        code: "REG_0_UltraStable",
        decay_add_ppm: -220,
        prof_bp: 10600,
    },
    RegimeSpec {
        id: 1,
        code: "REG_1_SlowDecayHighBase",
        decay_add_ppm: -110,
        prof_bp: 10300,
    },
    RegimeSpec {
        id: 2,
        code: "REG_2_ModerateBalanced",
        decay_add_ppm: 0,
        prof_bp: 10000,
    },
    RegimeSpec {
        id: 3,
        code: "REG_3_StandardTurnover",
        decay_add_ppm: 140,
        prof_bp: 9700,
    },
    RegimeSpec {
        id: 4,
        code: "REG_4_RapidObsolescence",
        decay_add_ppm: 290,
        prof_bp: 9400,
    },
    RegimeSpec {
        id: 5,
        code: "REG_5_HighAttritionLow",
        decay_add_ppm: 450,
        prof_bp: 9050,
    },
    RegimeSpec {
        id: 6,
        code: "REG_6_SteepSkillCliff",
        decay_add_ppm: 620,
        prof_bp: 8700,
    },
    RegimeSpec {
        id: 7,
        code: "REG_7_CredentialMismatch",
        decay_add_ppm: 800,
        prof_bp: 8350,
    },
    RegimeSpec {
        id: 8,
        code: "REG_8_SevereDecayCrisis",
        decay_add_ppm: 1020,
        prof_bp: 7900,
    },
];

#[derive(Clone, Copy, Debug)]
pub struct CostSpec {
    pub id: usize,
    pub code: &'static str,
    pub cost_mult_bp: i32,
}

pub const COSTS: [CostSpec; NUM_COST] = [
    CostSpec {
        id: 0,
        code: "COST_0_SubsidizedLow",
        cost_mult_bp: 7200,
    },
    CostSpec {
        id: 1,
        code: "COST_1_ModerateLow",
        cost_mult_bp: 8600,
    },
    CostSpec {
        id: 2,
        code: "COST_2_Standard",
        cost_mult_bp: 10000,
    },
    CostSpec {
        id: 3,
        code: "COST_3_Elevated",
        cost_mult_bp: 11800,
    },
    CostSpec {
        id: 4,
        code: "COST_4_HighTransition",
        cost_mult_bp: 13800,
    },
];

#[derive(Clone, Copy, Debug)]
pub struct CapSpec {
    pub id: usize,
    pub code: &'static str,
    pub cap_mult_bp: i32,
}

pub const CAPACITIES: [CapSpec; NUM_CAP] = [
    CapSpec {
        id: 0,
        code: "CAP_0_Constrained",
        cap_mult_bp: 6200,
    },
    CapSpec {
        id: 1,
        code: "CAP_1_Tight",
        cap_mult_bp: 8000,
    },
    CapSpec {
        id: 2,
        code: "CAP_2_Balanced",
        cap_mult_bp: 10000,
    },
    CapSpec {
        id: 3,
        code: "CAP_3_Expanded",
        cap_mult_bp: 12200,
    },
    CapSpec {
        id: 4,
        code: "CAP_4_HighThroughput",
        cap_mult_bp: 14800,
    },
];

#[derive(Clone, Copy, Debug)]
pub struct ContractSpec {
    pub id: usize,
    pub code: &'static str,
    pub friction_cost: i32,
    pub match_bonus_bp: i32,
}

pub const CONTRACTS: [ContractSpec; NUM_CONTRACT] = [
    ContractSpec {
        id: 0,
        code: "CONT_0_StrictSingleSector",
        friction_cost: 68,
        match_bonus_bp: 9200,
    },
    ContractSpec {
        id: 1,
        code: "CONT_1_StandardVerify",
        friction_cost: 46,
        match_bonus_bp: 9700,
    },
    ContractSpec {
        id: 2,
        code: "CONT_2_MutualRecognition",
        friction_cost: 30,
        match_bonus_bp: 10150,
    },
    ContractSpec {
        id: 3,
        code: "CONT_3_FastTrackEscrow",
        friction_cost: 18,
        match_bonus_bp: 10500,
    },
    ContractSpec {
        id: 4,
        code: "CONT_4_OpenPortable",
        friction_cost: 8,
        match_bonus_bp: 10900,
    },
];

#[derive(Clone, Copy, Debug)]
pub struct PolicySpec {
    pub id: usize,
    pub code: &'static str,
    pub match_boost_bp: i32,
    pub decay_mitigate_bp: i32,
    pub training_subsidy: i32,
    pub seat_coord_bp: i32,
    pub contract_red_bp: i32,
    pub direct_place_bp: i32,
    pub overtime_penalty: i32,
}

pub const POLICIES: [PolicySpec; NUM_POLICY] = [
    PolicySpec {
        id: 0,
        code: "POL_0_NoIntervention",
        match_boost_bp: 0,
        decay_mitigate_bp: 0,
        training_subsidy: 0,
        seat_coord_bp: 0,
        contract_red_bp: 0,
        direct_place_bp: 0,
        overtime_penalty: 0,
    },
    PolicySpec {
        id: 1,
        code: "POL_1_TrainingSubsidy",
        match_boost_bp: 250,
        decay_mitigate_bp: 160,
        training_subsidy: 34,
        seat_coord_bp: 450,
        contract_red_bp: 600,
        direct_place_bp: 350,
        overtime_penalty: 6,
    },
    PolicySpec {
        id: 2,
        code: "POL_2_JointApprenticeship",
        match_boost_bp: 420,
        decay_mitigate_bp: 220,
        training_subsidy: 18,
        seat_coord_bp: 750,
        contract_red_bp: 900,
        direct_place_bp: 550,
        overtime_penalty: 8,
    },
    PolicySpec {
        id: 3,
        code: "POL_3_PortableCredentials",
        match_boost_bp: 780,
        decay_mitigate_bp: 140,
        training_subsidy: 12,
        seat_coord_bp: 300,
        contract_red_bp: 2600,
        direct_place_bp: 950,
        overtime_penalty: 10,
    },
    PolicySpec {
        id: 4,
        code: "POL_4_OpenExchange",
        match_boost_bp: 950,
        decay_mitigate_bp: 190,
        training_subsidy: 15,
        seat_coord_bp: 600,
        contract_red_bp: 1800,
        direct_place_bp: 850,
        overtime_penalty: 12,
    },
    PolicySpec {
        id: 5,
        code: "POL_5_PlacementGuarantee",
        match_boost_bp: 520,
        decay_mitigate_bp: 240,
        training_subsidy: 22,
        seat_coord_bp: 850,
        contract_red_bp: 2200,
        direct_place_bp: 1100,
        overtime_penalty: 14,
    },
    PolicySpec {
        id: 6,
        code: "POL_6_SeatCapacityCoord",
        match_boost_bp: 360,
        decay_mitigate_bp: 210,
        training_subsidy: 16,
        seat_coord_bp: 1950,
        contract_red_bp: 1100,
        direct_place_bp: 650,
        overtime_penalty: 10,
    },
    PolicySpec {
        id: 7,
        code: "POL_7_CrossSectorRotation",
        match_boost_bp: 880,
        decay_mitigate_bp: 320,
        training_subsidy: 20,
        seat_coord_bp: 900,
        contract_red_bp: 1600,
        direct_place_bp: 750,
        overtime_penalty: 15,
    },
    PolicySpec {
        id: 8,
        code: "POL_8_BalancedKoryu",
        match_boost_bp: 1050,
        decay_mitigate_bp: 390,
        training_subsidy: 30,
        seat_coord_bp: 1850,
        contract_red_bp: 2800,
        direct_place_bp: 1250,
        overtime_penalty: 18,
    },
];

#[derive(Clone, Copy, Debug)]
pub struct CriteriaSpec {
    pub id: &'static str,
    pub description: &'static str,
    pub threshold: &'static str,
}

pub const CRITERIA_SPECS: [CriteriaSpec; NUM_CRITERIA] = [
    CriteriaSpec { id: "C01_ExactDimensions",      description: "1,088 entities, 352 roles, 32 ecosystems, 660 steps, 101,250 scenarios", threshold: "exact match" },
    CriteriaSpec { id: "C02_RoleCoverage",         description: "All 352 roles used >=3x with unique jobdesks; 1 role & 1 eco/entity", threshold: "unused=0, min>=3" },
    CriteriaSpec { id: "C03_AllPairsComputed",     description: "Every scenario observed_pairs computed from loop = 1,182,656, miss=0, self=0", threshold: "101250/101250" },
    CriteriaSpec { id: "C04_HoleNegControl",       description: "Negative control: holed pair table detects missing_pairs >= 1", threshold: "missing_pairs=1" },
    CriteriaSpec { id: "C05_ReferenceTrace",       description: "Reference trace covers all 1,182,656 unique pairs with valid steps 0..659", threshold: "1182656 unique" },
    CriteriaSpec { id: "C06_HoursLedger",          description: "Exact integer competency-hour ledger (offered == placed+reskilled+rejected+decayed+queued)", threshold: "unbalanced=0" },
    CriteriaSpec { id: "C07_FiniteBounds",         description: "All scenario metrics finite and within model bounds", threshold: "non_finite=0, oob=0" },
    CriteriaSpec { id: "C08_HandFixtures",         description: "Hand-calculated matching, rejection, decay, conversion & 96 eco fixtures match", threshold: "96/96 + model" },
    CriteriaSpec { id: "C09_EcosystemDistinct",    description: "Benchmark 32 ecosystems are substantively distinct", threshold: ">=24/32 distinct" },
    CriteriaSpec { id: "C10_DeterminismParity",    description: "Two full runs and worker threads 1/2/4/8 produce identical hashes", threshold: "all hashes equal" },
    CriteriaSpec { id: "C11_OutputVolumes",        description: ">=101,250 scenario rows, >=6,955 valid XML SVGs <=15KB, >=109,957 manifest", threshold: "all >= target" },
    CriteriaSpec { id: "C12_NoConstantColumns",    description: "Zero constant columns in scenarios_all.csv", threshold: "const_cols=0" },
    CriteriaSpec { id: "C13_AntiVacuous",          description: "vacuous_flags empty or explained; no always-0/1 degenerate flags", threshold: "flags=0" },
    CriteriaSpec { id: "C14_NegativeControls",     description: "Negative controls fail as expected (zero-cap, high-decay, zero-offer, holed)", threshold: "all neg fail" },
    CriteriaSpec { id: "C15_ArchiveParity",        description: "scenarios_all.csv.gz & svgs_all.tar.gz pass verify; results.json synced after", threshold: "verify OK" },
    CriteriaSpec { id: "C16_LogicalRustLines",     description: "Logical Rust source lines >= 2,943 (excluding generated tables)", threshold: ">=2943 lines" },
    CriteriaSpec { id: "C17_CRNSignificance",      description: "CRN 9-policy contrast evaluated with >=3 SE threshold", threshold: "reported honestly" },
    CriteriaSpec { id: "C18_CleanTracked",         description: "No /Users/, file://, reference.md, RULES.md, target/, binaries tracked", threshold: "clean" },
    CriteriaSpec { id: "C19_SyntheticScope",       description: "All outputs strictly scoped to synthetic skill-exchange model", threshold: "disclaimer present" },
    CriteriaSpec { id: "C20_EcosystemConservation",description: "Total hours_in == hours_out per ecosystem on every scenario", threshold: "eco_unbalanced=0" },
    CriteriaSpec { id: "C21_DecaySensitivity",     description: "Changing decay regime shifts primary metric >= 3 SE on sentinel reps", threshold: "|t_stat| >= 3.0" },
    CriteriaSpec { id: "C22_CSVSchemaParity",      description: "CSV column count & order consistent with SPEC, no empty/NaN values", threshold: "schema_mismatch=0" },
    CriteriaSpec { id: "C23_WorkerArchParity",     description: "CSV hash identical across 1/2/4/8 threads & 2 full runs; target_arch logged", threshold: "parity=true" },
    CriteriaSpec { id: "C24_UpscaleVerified",      description: "Every 12a scale metric >= 11f actual x 1.25", threshold: "all >= 1.25x" },
];

pub const ROLE_TITLES: [&str; ROLES_PER_FAMILY] = [
    "WorkforcePlanner",
    "TalentRecruiter",
    "CompetencyAssessor",
    "SkillTrainer",
    "CredentialVerifier",
    "ApprenticeshipLiaison",
    "PlacementCoordinator",
    "ReskillMentor",
    "CapacityAllocator",
    "TransitionFunder",
    "AuditSteward",
];

pub const ROLE_ACTIONS: [&str; ROLES_PER_FAMILY] = [
    "forecast_demand_offer",
    "source_internal_talent",
    "assess_skill_proficiency",
    "deliver_reskill_module",
    "verify_portable_credential",
    "coordinate_joint_apprenticeship",
    "execute_sector_placement",
    "mentor_cross_sector_transition",
    "allocate_training_seats",
    "disburse_transition_subsidy",
    "audit_hour_conservation",
];

#[derive(Clone, Debug)]
pub struct RoleSpec {
    pub idx: usize,
    pub id: String,
    pub family_id: usize,
    pub sub_role: usize,
    pub name: String,
    pub jobdesk: String,
    pub seat_limit: i32,
    pub auth_mask: u32,
}

#[derive(Clone, Debug)]
pub struct EntitySpec {
    pub idx: usize,
    pub id: String,
    pub eco_id: usize,
    pub role_idx: usize,
    pub role_id: String,
    pub seat_capacity: i32,
    pub decay_tol_ppm: i32,
    pub unit_cost: i32,
}

pub fn build_roles_352() -> Vec<RoleSpec> {
    let mut roles = Vec::with_capacity(NUM_ROLES);
    for (f, eco_spec) in ECOSYSTEMS.iter().enumerate().take(NUM_FAMILIES) {
        let eco_name = eco_spec.name;
        for r in 0..ROLES_PER_FAMILY {
            let idx = f * ROLES_PER_FAMILY + r;
            let title = ROLE_TITLES[r];
            let action = ROLE_ACTIONS[r];
            let id = format!("R{:03}", idx);
            let name = format!("{}_{}", eco_name, title);
            let jobdesk = format!(
                "{} in {} sector: {} (tier {}, seat_cap {})",
                title,
                eco_name,
                action,
                (r % 4) + 1,
                380 + (r as i32) * 28 + (f as i32) * 4
            );
            let seat_limit = 380 + (r as i32) * 28 + (f as i32) * 4;
            let auth_mask = (1u32 << r) | (1u32 << ((r + 1) % ROLES_PER_FAMILY));
            roles.push(RoleSpec {
                idx,
                id,
                family_id: f,
                sub_role: r,
                name,
                jobdesk,
                seat_limit,
                auth_mask,
            });
        }
    }
    roles
}

pub fn build_role_compat_matrix(roles: &[RoleSpec]) -> Vec<Vec<i32>> {
    let mut mat = vec![vec![0i32; NUM_ROLES]; NUM_ROLES];
    for (i, ri) in roles.iter().enumerate() {
        for (j, rj) in roles.iter().enumerate() {
            let mut score = 5300i32;
            if ri.family_id == rj.family_id {
                score += 2200;
            } else if ((ECOSYSTEMS[ri.family_id].synergy_mask >> rj.family_id) & 1) == 1 {
                score += 1250;
            }
            if ri.sub_role == rj.sub_role {
                score += 950;
            } else if (ri.auth_mask & rj.auth_mask) != 0 {
                score += 550;
            } else {
                let diff = (ri.sub_role as i32 - rj.sub_role as i32).abs();
                score -= diff * 140;
            }
            mat[i][j] = score.clamp(1500, 9900);
        }
    }
    mat
}

pub fn build_entities_1088(roles: &[RoleSpec]) -> Vec<EntitySpec> {
    let mut entities = Vec::with_capacity(NUM_ENTITIES);
    for e in 0..NUM_ENTITIES {
        let eco_id = e / ENTITIES_PER_ECO;
        let local = e % ENTITIES_PER_ECO;
        let sub_role = local % ROLES_PER_FAMILY;
        let role_idx = eco_id * ROLES_PER_FAMILY + sub_role;
        let mut rng = Xoshiro256::new(derive_entity_seed(MASTER_SEED, e));
        let jitter_cap = (rng.next_bounded(140) as i32) - 70;
        let jitter_tol = (rng.next_bounded(240) as i32) - 120;
        let jitter_cost = (rng.next_bounded(18) as i32) - 9;

        let eco = &ECOSYSTEMS[eco_id];
        entities.push(EntitySpec {
            idx: e,
            id: format!("ENT_{:04}", e),
            eco_id,
            role_idx,
            role_id: roles[role_idx].id.clone(),
            seat_capacity: (eco.base_seat_cap + jitter_cap).max(200),
            decay_tol_ppm: (eco.reject_thresh_ppm + jitter_tol).max(900),
            unit_cost: (eco.base_trans_cost + jitter_cost).max(20),
        });
    }
    entities
}

#[derive(Clone, Debug)]
pub struct RegistryAudit {
    pub ok: bool,
    pub total_entities: usize,
    pub total_roles: usize,
    pub total_ecosystems: usize,
    pub unused_roles: usize,
    pub min_role_count: usize,
    pub min_eco_count: usize,
    pub duplicate_jobdesks: usize,
}

pub fn audit_registry(roles: &[RoleSpec], entities: &[EntitySpec]) -> RegistryAudit {
    let mut role_counts = vec![0usize; NUM_ROLES];
    let mut eco_counts = vec![0usize; NUM_ECOSYSTEMS];
    for ent in entities {
        if ent.role_idx < NUM_ROLES {
            role_counts[ent.role_idx] += 1;
        }
        if ent.eco_id < NUM_ECOSYSTEMS {
            eco_counts[ent.eco_id] += 1;
        }
    }
    let unused_roles = role_counts.iter().filter(|&&c| c == 0).count();
    let min_role_count = role_counts.iter().copied().min().unwrap_or(0);
    let min_eco_count = eco_counts.iter().copied().min().unwrap_or(0);

    let mut seen_jd = std::collections::HashSet::with_capacity(roles.len());
    let mut duplicate_jobdesks = 0usize;
    for r in roles {
        if !seen_jd.insert(r.jobdesk.as_str()) {
            duplicate_jobdesks += 1;
        }
    }

    let ok = entities.len() == NUM_ENTITIES
        && roles.len() == NUM_ROLES
        && unused_roles == 0
        && min_role_count >= 3
        && min_eco_count == ENTITIES_PER_ECO
        && duplicate_jobdesks == 0;

    RegistryAudit {
        ok,
        total_entities: entities.len(),
        total_roles: roles.len(),
        total_ecosystems: NUM_ECOSYSTEMS,
        unused_roles,
        min_role_count,
        min_eco_count,
        duplicate_jobdesks,
    }
}
