//! Factorial scenario grid (97,200 scenarios = 10 x 9 x 5 x 4 x 6 x 9),
//! operation rules (`RULE_0`..`RULE_5`), rain/amendment regimes, and 9 policies.

pub const NUM_DISTURBANCES: usize = 10;
pub const NUM_RAINS: usize = 9;
pub const NUM_AMENDMENTS: usize = 5;
pub const NUM_STORAGES: usize = 4;
pub const NUM_RULES: usize = 6;
pub const NUM_POLICIES: usize = 9;
pub const TOTAL_SCENARIOS: usize =
    NUM_DISTURBANCES * NUM_RAINS * NUM_AMENDMENTS * NUM_STORAGES * NUM_RULES * NUM_POLICIES;

pub const TICKS_PER_CYCLE: usize = 210;
pub const NUM_CYCLES: usize = 3;
pub const TOTAL_TICKS: usize = TICKS_PER_CYCLE * NUM_CYCLES; // 630

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum FarmDisturbance {
    D0Nominal = 0,
    D1ClusteredHeavyRain = 1,
    D2ProlongedWetSpell = 2,
    D3DoubleRainPulse = 3,
    D4ShortExtremeStorm = 4,
    D5ManureShortage = 5,
    D6ExcessManureLoad = 6,
    D7RotationBreak = 7,
    D8DroughtStress = 8,
    D9CompoundRainShortageBreak = 9,
}

impl FarmDisturbance {
    pub fn from_idx(idx: usize) -> Self {
        match idx {
            0 => Self::D0Nominal,
            1 => Self::D1ClusteredHeavyRain,
            2 => Self::D2ProlongedWetSpell,
            3 => Self::D3DoubleRainPulse,
            4 => Self::D4ShortExtremeStorm,
            5 => Self::D5ManureShortage,
            6 => Self::D6ExcessManureLoad,
            7 => Self::D7RotationBreak,
            8 => Self::D8DroughtStress,
            _ => Self::D9CompoundRainShortageBreak,
        }
    }

    pub fn code(self) -> &'static str {
        match self {
            Self::D0Nominal => "D0_Nominal",
            Self::D1ClusteredHeavyRain => "D1_ClusteredHeavyRain",
            Self::D2ProlongedWetSpell => "D2_ProlongedWetSpell",
            Self::D3DoubleRainPulse => "D3_DoubleRainPulse",
            Self::D4ShortExtremeStorm => "D4_ShortExtremeStorm",
            Self::D5ManureShortage => "D5_ManureShortage",
            Self::D6ExcessManureLoad => "D6_ExcessManureLoad",
            Self::D7RotationBreak => "D7_RotationBreak",
            Self::D8DroughtStress => "D8_DroughtStress",
            Self::D9CompoundRainShortageBreak => "D9_CompoundRainShortageBreak",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum RainRegime {
    Rain0Dry = 0,
    Rain1LightBroad = 1,
    Rain2MedLocal = 2,
    Rain3HeavyShort = 3,
    Rain4TwinPulse = 4,
    Rain5ClusteredDistrict = 5,
    Rain6ExpWetTail = 6,
    Rain7TripleEscalating = 7,
    Rain8CrossDistrictLag = 8,
}

impl RainRegime {
    pub fn from_idx(idx: usize) -> Self {
        match idx {
            0 => Self::Rain0Dry,
            1 => Self::Rain1LightBroad,
            2 => Self::Rain2MedLocal,
            3 => Self::Rain3HeavyShort,
            4 => Self::Rain4TwinPulse,
            5 => Self::Rain5ClusteredDistrict,
            6 => Self::Rain6ExpWetTail,
            7 => Self::Rain7TripleEscalating,
            _ => Self::Rain8CrossDistrictLag,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum AmendmentRegime {
    Amd0LowNarrow = 0,
    Amd1MedPos = 1,
    Amd2HighDistrictCorr = 2,
    Amd3SeasonalOsc = 3,
    Amd4ZeroInflatedSpike = 4,
}

impl AmendmentRegime {
    pub fn from_idx(idx: usize) -> Self {
        match idx {
            0 => Self::Amd0LowNarrow,
            1 => Self::Amd1MedPos,
            2 => Self::Amd2HighDistrictCorr,
            3 => Self::Amd3SeasonalOsc,
            _ => Self::Amd4ZeroInflatedSpike,
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum FarmRule {
    YieldFirst = 0,
    LeachMinimizing = 1,
    RotationAdaptive = 2,
    CircularFirst = 3,
    CostFirst = 4,
    SeasonalSplit = 5,
}

impl FarmRule {
    pub fn from_idx(idx: usize) -> Self {
        match idx {
            0 => Self::YieldFirst,
            1 => Self::LeachMinimizing,
            2 => Self::RotationAdaptive,
            3 => Self::CircularFirst,
            4 => Self::CostFirst,
            _ => Self::SeasonalSplit,
        }
    }

    /// Returns `(uptake_mult, leach_shield_mult, transfer_mult, rotation_mult)`.
    pub fn priority_weights(self, cycle: usize, district_rain: f64) -> (f64, f64, f64, f64) {
        match self {
            Self::YieldFirst => (1.22, 0.94, 0.96, 0.95),
            Self::LeachMinimizing => (0.96, 1.24, 1.02, 1.10),
            Self::RotationAdaptive => {
                if district_rain > 0.65 {
                    (0.98, 1.18, 1.00, 1.22)
                } else {
                    (1.10, 1.05, 1.04, 1.16)
                }
            }
            Self::CircularFirst => (1.02, 1.04, 1.28, 1.06),
            Self::CostFirst => (1.08, 0.98, 0.84, 0.96),
            Self::SeasonalSplit => match cycle % 3 {
                0 => (1.14, 1.02, 1.06, 1.08),
                1 => (1.00, 1.16, 1.02, 1.14),
                _ => (1.06, 1.08, 1.12, 1.02),
            },
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub struct MezzadriaLevers {
    pub id: usize,
    pub code: &'static str,
    pub legume_mandate_boost: f64,      // POL_1: boosts N fixation, reduces cash-crop offtake
    pub cash_crop_land_penalty: f64,
    pub cover_crop_boost: f64,          // POL_2: lagged cover crop establishment
    pub shared_land_budget_cap: f64,
    pub manure_export_boost: f64,       // POL_3: boosts inter-farm transfer, reduces source soil N
    pub riparian_protection_frac: f64,  // POL_4: lowers protected leachate, concentrates downslope
    pub riparian_neighbor_conc: f64,
    pub split_app_leach_reduction: f64, // POL_5: lowers leaching, delays N availability
    pub split_app_delay_factor: f64,
    pub compost_centralization: f64,    // POL_6: raises CompostYards throughput, adds haul load
    pub coop_trade_corridor_boost: f64, // POL_7: raises inter-farm connectivity, shares haul budget
}

impl MezzadriaLevers {
    pub fn for_policy(policy_id: usize) -> Self {
        match policy_id {
            0 => Self {
                id: 0,
                code: "POL_0_Control",
                legume_mandate_boost: 0.0,
                cash_crop_land_penalty: 0.0,
                cover_crop_boost: 0.0,
                shared_land_budget_cap: 1.0,
                manure_export_boost: 0.0,
                riparian_protection_frac: 0.0,
                riparian_neighbor_conc: 0.0,
                split_app_leach_reduction: 0.0,
                split_app_delay_factor: 0.0,
                compost_centralization: 0.0,
                coop_trade_corridor_boost: 0.0,
            },
            1 => Self {
                id: 1,
                code: "POL_1_LegumeMandate",
                legume_mandate_boost: 0.48,
                cash_crop_land_penalty: 0.16,
                cover_crop_boost: 0.0,
                shared_land_budget_cap: 1.0,
                manure_export_boost: 0.0,
                riparian_protection_frac: 0.0,
                riparian_neighbor_conc: 0.0,
                split_app_leach_reduction: 0.0,
                split_app_delay_factor: 0.0,
                compost_centralization: 0.0,
                coop_trade_corridor_boost: 0.0,
            },
            2 => Self {
                id: 2,
                code: "POL_2_PhasedCoverCrops",
                legume_mandate_boost: 0.0,
                cash_crop_land_penalty: 0.0,
                cover_crop_boost: 0.55,
                shared_land_budget_cap: 1.0,
                manure_export_boost: 0.0,
                riparian_protection_frac: 0.0,
                riparian_neighbor_conc: 0.0,
                split_app_leach_reduction: 0.0,
                split_app_delay_factor: 0.0,
                compost_centralization: 0.0,
                coop_trade_corridor_boost: 0.0,
            },
            3 => Self {
                id: 3,
                code: "POL_3_DirectedManureExport",
                legume_mandate_boost: 0.0,
                cash_crop_land_penalty: 0.0,
                cover_crop_boost: 0.0,
                shared_land_budget_cap: 1.0,
                manure_export_boost: 0.45,
                riparian_protection_frac: 0.0,
                riparian_neighbor_conc: 0.0,
                split_app_leach_reduction: 0.0,
                split_app_delay_factor: 0.0,
                compost_centralization: 0.0,
                coop_trade_corridor_boost: 0.0,
            },
            4 => Self {
                id: 4,
                code: "POL_4_RiparianDrainage",
                legume_mandate_boost: 0.0,
                cash_crop_land_penalty: 0.0,
                cover_crop_boost: 0.0,
                shared_land_budget_cap: 1.0,
                manure_export_boost: 0.0,
                riparian_protection_frac: 0.26,
                riparian_neighbor_conc: 0.16,
                split_app_leach_reduction: 0.0,
                split_app_delay_factor: 0.0,
                compost_centralization: 0.0,
                coop_trade_corridor_boost: 0.0,
            },
            5 => Self {
                id: 5,
                code: "POL_5_AdaptiveSplitApp",
                legume_mandate_boost: 0.0,
                cash_crop_land_penalty: 0.0,
                cover_crop_boost: 0.0,
                shared_land_budget_cap: 1.0,
                manure_export_boost: 0.0,
                riparian_protection_frac: 0.0,
                riparian_neighbor_conc: 0.0,
                split_app_leach_reduction: 0.28,
                split_app_delay_factor: 0.22,
                compost_centralization: 0.0,
                coop_trade_corridor_boost: 0.0,
            },
            6 => Self {
                id: 6,
                code: "POL_6_CentralCompostYards",
                legume_mandate_boost: 0.0,
                cash_crop_land_penalty: 0.0,
                cover_crop_boost: 0.0,
                shared_land_budget_cap: 1.0,
                manure_export_boost: 0.12,
                riparian_protection_frac: 0.0,
                riparian_neighbor_conc: 0.0,
                split_app_leach_reduction: 0.0,
                split_app_delay_factor: 0.0,
                compost_centralization: 0.44,
                coop_trade_corridor_boost: 0.0,
            },
            7 => Self {
                id: 7,
                code: "POL_7_CoopTradeCorridors",
                legume_mandate_boost: 0.10,
                cash_crop_land_penalty: 0.05,
                cover_crop_boost: 0.12,
                shared_land_budget_cap: 0.90,
                manure_export_boost: 0.22,
                riparian_protection_frac: 0.0,
                riparian_neighbor_conc: 0.0,
                split_app_leach_reduction: 0.0,
                split_app_delay_factor: 0.0,
                compost_centralization: 0.10,
                coop_trade_corridor_boost: 0.36,
            },
            _ => Self {
                id: 8,
                code: "POL_8_LegumePlusCoverPkg",
                legume_mandate_boost: 0.42,
                cash_crop_land_penalty: 0.20,
                cover_crop_boost: 0.38,
                shared_land_budget_cap: 0.68, // Shared land & budget cap creates POL_1 x POL_2 interaction
                manure_export_boost: 0.0,
                riparian_protection_frac: 0.0,
                riparian_neighbor_conc: 0.0,
                split_app_leach_reduction: 0.0,
                split_app_delay_factor: 0.0,
                compost_centralization: 0.0,
                coop_trade_corridor_boost: 0.10,
            },
        }
    }
}

pub fn storage_capacity_factor(stor_idx: usize) -> f64 {
    match stor_idx {
        0 => 0.55,
        1 => 0.80,
        2 => 1.05,
        _ => 1.40,
    }
}

#[derive(Clone, Copy, Debug)]
pub struct MezzadriaScenario {
    pub id: u32,
    pub disturbance: FarmDisturbance,
    pub rain: RainRegime,
    pub amendment: AmendmentRegime,
    pub storage_idx: usize,
    pub storage_factor: f64,
    pub rule: FarmRule,
    pub policy_id: usize,
    pub crn_seed: u64,
}

impl MezzadriaScenario {
    pub fn from_id(id: u32) -> Self {
        let mut rem = id as usize;
        let policy_id = rem % NUM_POLICIES;
        rem /= NUM_POLICIES;
        let rule_idx = rem % NUM_RULES;
        rem /= NUM_RULES;
        let storage_idx = rem % NUM_STORAGES;
        rem /= NUM_STORAGES;
        let amd_idx = rem % NUM_AMENDMENTS;
        rem /= NUM_AMENDMENTS;
        let rain_idx = rem % NUM_RAINS;
        rem /= NUM_RAINS;
        let dist_idx = rem % NUM_DISTURBANCES;

        let base_combo = (id as u64) / (NUM_POLICIES as u64);
        let crn_seed = 0x4D45_5A5A_4144_0001_u64 ^ base_combo.wrapping_mul(0x9E37_79B9_7F4A_7C15);

        Self {
            id,
            disturbance: FarmDisturbance::from_idx(dist_idx),
            rain: RainRegime::from_idx(rain_idx),
            amendment: AmendmentRegime::from_idx(amd_idx),
            storage_idx,
            storage_factor: storage_capacity_factor(storage_idx),
            rule: FarmRule::from_idx(rule_idx),
            policy_id,
            crn_seed,
        }
    }
}
