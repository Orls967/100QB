//! Factorial scenario grid (97,200 scenarios = 10 x 9 x 5 x 4 x 6 x 9),
//! operation rules, disturbance profiles, and 9 policy levers.

pub const NUM_DISTURBANCES: usize = 10;
pub const NUM_STORMS: usize = 9;
pub const NUM_SEDIMENTS: usize = 5;
pub const NUM_CAPACITIES: usize = 4;
pub const NUM_RULES: usize = 6;
pub const NUM_POLICIES: usize = 9;
pub const TOTAL_SCENARIOS: usize =
    NUM_DISTURBANCES * NUM_STORMS * NUM_SEDIMENTS * NUM_CAPACITIES * NUM_RULES * NUM_POLICIES;

pub const TICKS_PER_CYCLE: usize = 210;
pub const NUM_CYCLES: usize = 3;
pub const TOTAL_TICKS: usize = TICKS_PER_CYCLE * NUM_CYCLES; // 630

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Disturbance {
    D0Nominal = 0,
    D1ClusteredStorm = 1,
    D2ProlongedSurge = 2,
    D3DoubleStormPulse = 3,
    D4ShortExtremeImpulse = 4,
    D5LowSedimentSupply = 5,
    D6ExcessSedimentLoad = 6,
    D7LandConversionCorridor = 7,
    D8SalinityStress = 8,
    D9CompoundStormConversion = 9,
}

impl Disturbance {
    pub fn from_idx(idx: usize) -> Self {
        match idx {
            0 => Self::D0Nominal,
            1 => Self::D1ClusteredStorm,
            2 => Self::D2ProlongedSurge,
            3 => Self::D3DoubleStormPulse,
            4 => Self::D4ShortExtremeImpulse,
            5 => Self::D5LowSedimentSupply,
            6 => Self::D6ExcessSedimentLoad,
            7 => Self::D7LandConversionCorridor,
            8 => Self::D8SalinityStress,
            _ => Self::D9CompoundStormConversion,
        }
    }

    pub fn code(self) -> &'static str {
        match self {
            Self::D0Nominal => "D0_Nominal",
            Self::D1ClusteredStorm => "D1_ClusteredStorm",
            Self::D2ProlongedSurge => "D2_ProlongedSurge",
            Self::D3DoubleStormPulse => "D3_DoubleStormPulse",
            Self::D4ShortExtremeImpulse => "D4_ShortExtremeImpulse",
            Self::D5LowSedimentSupply => "D5_LowSedimentSupply",
            Self::D6ExcessSedimentLoad => "D6_ExcessSedimentLoad",
            Self::D7LandConversionCorridor => "D7_LandConversionCorridor",
            Self::D8SalinityStress => "D8_SalinityStress",
            Self::D9CompoundStormConversion => "D9_CompoundStormConversion",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum StormRegime {
    Storm0Calm = 0,
    Storm1LowBroad = 1,
    Storm2MedLocal = 2,
    Storm3HighShort = 3,
    Storm4TwinPulse = 4,
    Storm5ClusterCorridor = 5,
    Storm6ExpTail = 6,
    Storm7TripleEscalating = 7,
    Storm8CrossClusterLag = 8,
}

impl StormRegime {
    pub fn from_idx(idx: usize) -> Self {
        match idx {
            0 => Self::Storm0Calm,
            1 => Self::Storm1LowBroad,
            2 => Self::Storm2MedLocal,
            3 => Self::Storm3HighShort,
            4 => Self::Storm4TwinPulse,
            5 => Self::Storm5ClusterCorridor,
            6 => Self::Storm6ExpTail,
            7 => Self::Storm7TripleEscalating,
            _ => Self::Storm8CrossClusterLag,
        }
    }

    pub fn code(self) -> &'static str {
        match self {
            Self::Storm0Calm => "STORM_0_Calm",
            Self::Storm1LowBroad => "STORM_1_LowBroad",
            Self::Storm2MedLocal => "STORM_2_MedLocal",
            Self::Storm3HighShort => "STORM_3_HighShort",
            Self::Storm4TwinPulse => "STORM_4_TwinPulse",
            Self::Storm5ClusterCorridor => "STORM_5_ClusterCorridor",
            Self::Storm6ExpTail => "STORM_6_ExpTail",
            Self::Storm7TripleEscalating => "STORM_7_TripleEscalating",
            Self::Storm8CrossClusterLag => "STORM_8_CrossClusterLag",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum SedimentRegime {
    Sed0LowNarrow = 0,
    Sed1MedPos = 1,
    Sed2HighClusterCorr = 2,
    Sed3SeasonalOsc = 3,
    Sed4ZeroInflatedPulse = 4,
}

impl SedimentRegime {
    pub fn from_idx(idx: usize) -> Self {
        match idx {
            0 => Self::Sed0LowNarrow,
            1 => Self::Sed1MedPos,
            2 => Self::Sed2HighClusterCorr,
            3 => Self::Sed3SeasonalOsc,
            _ => Self::Sed4ZeroInflatedPulse,
        }
    }

    pub fn code(self) -> &'static str {
        match self {
            Self::Sed0LowNarrow => "SED_0_LowNarrow",
            Self::Sed1MedPos => "SED_1_MedPos",
            Self::Sed2HighClusterCorr => "SED_2_HighClusterCorr",
            Self::Sed3SeasonalOsc => "SED_3_SeasonalOsc",
            Self::Sed4ZeroInflatedPulse => "SED_4_ZeroInflatedPulse",
        }
    }
}

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum OperationRule {
    SedimentFirst = 0,
    HabitatFirst = 1,
    ClusterAdaptive = 2,
    ConnectivityFirst = 3,
    ProtectAssetsFirst = 4,
    BalancedRotation = 5,
}

impl OperationRule {
    pub fn from_idx(idx: usize) -> Self {
        match idx {
            0 => Self::SedimentFirst,
            1 => Self::HabitatFirst,
            2 => Self::ClusterAdaptive,
            3 => Self::ConnectivityFirst,
            4 => Self::ProtectAssetsFirst,
            _ => Self::BalancedRotation,
        }
    }

    pub fn code(self) -> &'static str {
        match self {
            Self::SedimentFirst => "RULE_0_SedimentFirst",
            Self::HabitatFirst => "RULE_1_HabitatFirst",
            Self::ClusterAdaptive => "RULE_2_ClusterAdaptive",
            Self::ConnectivityFirst => "RULE_3_ConnectivityFirst",
            Self::ProtectAssetsFirst => "RULE_4_ProtectAssetsFirst",
            Self::BalancedRotation => "RULE_5_BalancedRotation",
        }
    }

    /// Returns `(trapping_mult, recovery_mult, barrier_mult, corridor_mult)` at given cycle (0..3).
    pub fn priority_weights(self, cycle: usize, cluster_stress: f64) -> (f64, f64, f64, f64) {
        match self {
            Self::SedimentFirst => (1.22, 0.96, 0.98, 0.95),
            Self::HabitatFirst => (1.02, 1.24, 0.96, 1.18),
            Self::ClusterAdaptive => {
                if cluster_stress > 0.45 {
                    (1.12, 1.08, 1.20, 1.05)
                } else {
                    (1.05, 1.12, 0.95, 1.10)
                }
            }
            Self::ConnectivityFirst => (0.98, 1.16, 0.94, 1.28),
            Self::ProtectAssetsFirst => (0.95, 0.94, 1.26, 0.92),
            Self::BalancedRotation => match cycle % 3 {
                0 => (1.16, 1.00, 1.00, 1.02),
                1 => (1.00, 1.16, 1.02, 1.14),
                _ => (1.04, 1.06, 1.16, 1.04),
            },
        }
    }
}

#[derive(Clone, Copy, Debug)]
pub struct PolicyLevers {
    pub id: usize,
    pub code: &'static str,
    pub zoning_corridor_protection: f64, // reduces conversion, limits fishpond land
    pub fishpond_land_penalty: f64,
    pub restoration_rate_boost: f64,     // lagged propagule planting
    pub restoration_budget_cap: f64,
    pub sediment_bypass_frac: f64,       // POL_3: increases export, reduces local trap/bed
    pub barrier_protection_frac: f64,    // POL_4: reduces protected exposure, reflects to neighbor
    pub barrier_reflection_frac: f64,
    pub gate_retention_boost: f64,       // POL_5: increases retention, restricts pond exchange
    pub gate_exchange_penalty: f64,
    pub setback_storage_attenuation: f64, // POL_6: reduces asset surge, uses land capacity
    pub corridor_connectivity_boost: f64, // POL_7: boosts corridor recovery, shares budget
}

impl PolicyLevers {
    pub fn for_policy(policy_id: usize) -> Self {
        match policy_id {
            0 => Self {
                id: 0,
                code: "POL_0_Control",
                zoning_corridor_protection: 0.0,
                fishpond_land_penalty: 0.0,
                restoration_rate_boost: 0.0,
                restoration_budget_cap: 1.0,
                sediment_bypass_frac: 0.0,
                barrier_protection_frac: 0.0,
                barrier_reflection_frac: 0.0,
                gate_retention_boost: 0.0,
                gate_exchange_penalty: 0.0,
                setback_storage_attenuation: 0.0,
                corridor_connectivity_boost: 0.0,
            },
            1 => Self {
                id: 1,
                code: "POL_1_ProtectionZoning",
                zoning_corridor_protection: 0.42,
                fishpond_land_penalty: 0.22,
                restoration_rate_boost: 0.0,
                restoration_budget_cap: 1.0,
                sediment_bypass_frac: 0.0,
                barrier_protection_frac: 0.0,
                barrier_reflection_frac: 0.0,
                gate_retention_boost: 0.0,
                gate_exchange_penalty: 0.0,
                setback_storage_attenuation: 0.0,
                corridor_connectivity_boost: 0.0,
            },
            2 => Self {
                id: 2,
                code: "POL_2_PhasedRestoration",
                zoning_corridor_protection: 0.0,
                fishpond_land_penalty: 0.0,
                restoration_rate_boost: 0.52,
                restoration_budget_cap: 1.0,
                sediment_bypass_frac: 0.0,
                barrier_protection_frac: 0.0,
                barrier_reflection_frac: 0.0,
                gate_retention_boost: 0.0,
                gate_exchange_penalty: 0.0,
                setback_storage_attenuation: 0.0,
                corridor_connectivity_boost: 0.0,
            },
            3 => Self {
                id: 3,
                code: "POL_3_SedimentBypass",
                zoning_corridor_protection: 0.0,
                fishpond_land_penalty: 0.0,
                restoration_rate_boost: 0.0,
                restoration_budget_cap: 1.0,
                sediment_bypass_frac: 0.34,
                barrier_protection_frac: 0.0,
                barrier_reflection_frac: 0.0,
                gate_retention_boost: 0.0,
                gate_exchange_penalty: 0.0,
                setback_storage_attenuation: 0.0,
                corridor_connectivity_boost: 0.0,
            },
            4 => Self {
                id: 4,
                code: "POL_4_SurgeBarriers",
                zoning_corridor_protection: 0.0,
                fishpond_land_penalty: 0.0,
                restoration_rate_boost: 0.0,
                restoration_budget_cap: 1.0,
                sediment_bypass_frac: 0.0,
                barrier_protection_frac: 0.28,
                barrier_reflection_frac: 0.20,
                gate_retention_boost: 0.0,
                gate_exchange_penalty: 0.0,
                setback_storage_attenuation: 0.0,
                corridor_connectivity_boost: 0.0,
            },
            5 => Self {
                id: 5,
                code: "POL_5_AdaptiveRetentionGates",
                zoning_corridor_protection: 0.0,
                fishpond_land_penalty: 0.0,
                restoration_rate_boost: 0.0,
                restoration_budget_cap: 1.0,
                sediment_bypass_frac: 0.0,
                barrier_protection_frac: 0.0,
                barrier_reflection_frac: 0.0,
                gate_retention_boost: 0.32,
                gate_exchange_penalty: 0.26,
                setback_storage_attenuation: 0.0,
                corridor_connectivity_boost: 0.0,
            },
            6 => Self {
                id: 6,
                code: "POL_6_SetbackFloodStorage",
                zoning_corridor_protection: 0.10,
                fishpond_land_penalty: 0.12,
                restoration_rate_boost: 0.0,
                restoration_budget_cap: 1.0,
                sediment_bypass_frac: 0.0,
                barrier_protection_frac: 0.0,
                barrier_reflection_frac: 0.0,
                gate_retention_boost: 0.0,
                gate_exchange_penalty: 0.0,
                setback_storage_attenuation: 0.26,
                corridor_connectivity_boost: 0.0,
            },
            7 => Self {
                id: 7,
                code: "POL_7_PropaguleCorridors",
                zoning_corridor_protection: 0.14,
                fishpond_land_penalty: 0.08,
                restoration_rate_boost: 0.18,
                restoration_budget_cap: 0.90,
                sediment_bypass_frac: 0.0,
                barrier_protection_frac: 0.0,
                barrier_reflection_frac: 0.0,
                gate_retention_boost: 0.0,
                gate_exchange_penalty: 0.0,
                setback_storage_attenuation: 0.0,
                corridor_connectivity_boost: 0.35,
            },
            _ => Self {
                id: 8,
                code: "POL_8_ZoningPlusRestoration",
                zoning_corridor_protection: 0.38,
                fishpond_land_penalty: 0.25,
                restoration_rate_boost: 0.36,
                restoration_budget_cap: 0.68, // Shared land & budget cap creates non-additive POL_1 x POL_2 interaction
                sediment_bypass_frac: 0.0,
                barrier_protection_frac: 0.0,
                barrier_reflection_frac: 0.0,
                gate_retention_boost: 0.0,
                gate_exchange_penalty: 0.0,
                setback_storage_attenuation: 0.0,
                corridor_connectivity_boost: 0.12,
            },
        }
    }
}

pub fn capacity_factor(cap_idx: usize) -> f64 {
    match cap_idx {
        0 => 0.55,
        1 => 0.80,
        2 => 1.05,
        _ => 1.40,
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ScenarioSpec {
    pub id: u32,
    pub disturbance: Disturbance,
    pub storm: StormRegime,
    pub sediment: SedimentRegime,
    pub capacity_idx: usize,
    pub capacity_factor: f64,
    pub rule: OperationRule,
    pub policy_id: usize,
    pub crn_seed: u64,
}

impl ScenarioSpec {
    pub fn from_id(id: u32) -> Self {
        let mut rem = id as usize;
        let policy_id = rem % NUM_POLICIES;
        rem /= NUM_POLICIES;
        let rule_idx = rem % NUM_RULES;
        rem /= NUM_RULES;
        let capacity_idx = rem % NUM_CAPACITIES;
        rem /= NUM_CAPACITIES;
        let sed_idx = rem % NUM_SEDIMENTS;
        rem /= NUM_SEDIMENTS;
        let storm_idx = rem % NUM_STORMS;
        rem /= NUM_STORMS;
        let dist_idx = rem % NUM_DISTURBANCES;

        // CRN seed depends on all non-policy factors so POL_0..POL_8 share identical stochastic draws
        let base_combo = (id as u64) / (NUM_POLICIES as u64);
        let crn_seed = 0x504F_4C44_4552_0001_u64 ^ base_combo.wrapping_mul(0x9E37_79B9_7F4A_7C15);

        Self {
            id,
            disturbance: Disturbance::from_idx(dist_idx),
            storm: StormRegime::from_idx(storm_idx),
            sediment: SedimentRegime::from_idx(sed_idx),
            capacity_idx,
            capacity_factor: capacity_factor(capacity_idx),
            rule: OperationRule::from_idx(rule_idx),
            policy_id,
            crn_seed,
        }
    }
}
