pub const NUM_DISRUPTIONS: usize = 10;
pub const NUM_SED_REGIMES: usize = 9;
pub const NUM_FLOW_REGIMES: usize = 5;
pub const NUM_CAP_LEVELS: usize = 4;
pub const NUM_RULES: usize = 6;
pub const NUM_POLICIES: usize = 9;

pub const TOTAL_SCENARIOS: usize =
    NUM_DISRUPTIONS * NUM_SED_REGIMES * NUM_FLOW_REGIMES * NUM_CAP_LEVELS * NUM_RULES * NUM_POLICIES;

pub const DISRUPTION_NAMES: [&str; NUM_DISRUPTIONS] = [
    "D0_Nominal",
    "D1_StormSedimentPulse",
    "D2_FloodPeak",
    "D3_BankCollapse",
    "D4_DredgerBreakdown",
    "D5_DisposalSiteClosed",
    "D6_DroughtLowFlow",
    "D7_PermitDelay",
    "D8_LevyShortfall",
    "D9_CompoundStormBreakdown",
];

pub const SED_REGIME_NAMES: [&str; NUM_SED_REGIMES] = [
    "SED_0_LowSteady",
    "SED_1_MedSteady",
    "SED_2_Seasonal",
    "SED_3_ShortStormPulse",
    "SED_4_RightTailPulse",
    "SED_5_ContinuousBankErosion",
    "SED_6_DominantTributary",
    "SED_7_DelayedLoad",
    "SED_8_ClusterCorrelated",
];

pub const FLOW_REGIME_NAMES: [&str; NUM_FLOW_REGIMES] = [
    "FLOW_0_LowSteady",
    "FLOW_1_MedSeasonal",
    "FLOW_2_HighSteady",
    "FLOW_3_HeavyTailPeak",
    "FLOW_4_ClusterCorrelated",
];

pub const CAP_LEVEL_NAMES: [&str; NUM_CAP_LEVELS] = [
    "CAP_0_Constrained",
    "CAP_1_Moderate",
    "CAP_2_Enhanced",
    "CAP_3_HighReserve",
];

pub const RULE_NAMES: [&str; NUM_RULES] = [
    "RULE_0_DepthFirst",
    "RULE_1_FloodRiskFirst",
    "RULE_2_CostFirst",
    "RULE_3_NavigationFirst",
    "RULE_4_EcologyFirst",
    "RULE_5_AdaptiveCampaign",
];

pub const POLICY_NAMES: [&str; NUM_POLICIES] = [
    "POL_0_Control",
    "POL_1_UpstreamTraps",
    "POL_2_ScheduledMaintenance",
    "POL_3_BankStabilization",
    "POL_4_BeneficialReuse",
    "POL_5_ControlledFlushing",
    "POL_6_EmergencyFloodDredge",
    "POL_7_LevyIncrease",
    "POL_8_ComboTrapBank",
];

#[derive(Clone, Copy, Debug)]
pub struct CapacityClass {
    pub fleet_units: i64,
    pub disposal_cap_per_tick: i64,
    pub reuse_cap_per_tick: i64,
    pub init_fund_unit: i64,
    pub levy_per_tick: i64,
}

pub fn capacity_spec(cap_level: usize) -> CapacityClass {
    match cap_level {
        0 => CapacityClass {
            fleet_units: 4,
            disposal_cap_per_tick: 180,
            reuse_cap_per_tick: 70,
            init_fund_unit: 22_000,
            levy_per_tick: 110,
        },
        1 => CapacityClass {
            fleet_units: 6,
            disposal_cap_per_tick: 260,
            reuse_cap_per_tick: 110,
            init_fund_unit: 32_000,
            levy_per_tick: 155,
        },
        2 => CapacityClass {
            fleet_units: 8,
            disposal_cap_per_tick: 350,
            reuse_cap_per_tick: 155,
            init_fund_unit: 44_000,
            levy_per_tick: 205,
        },
        _ => CapacityClass {
            fleet_units: 11,
            disposal_cap_per_tick: 460,
            reuse_cap_per_tick: 210,
            init_fund_unit: 58_000,
            levy_per_tick: 265,
        },
    }
}

#[derive(Clone, Copy, Debug)]
pub struct ScenarioParams {
    pub scenario_id: usize,
    pub disruption: usize,
    pub sed_regime: usize,
    pub flow_regime: usize,
    pub cap_level: usize,
    pub rule: usize,
    pub policy: usize,
    pub crn_base_id: usize,
    pub is_sentinel: bool,
}

pub fn decode_scenario(scenario_id: usize) -> ScenarioParams {
    let policy = scenario_id % NUM_POLICIES;
    let rem0 = scenario_id / NUM_POLICIES;
    let rule = rem0 % NUM_RULES;
    let rem1 = rem0 / NUM_RULES;
    let cap_level = rem1 % NUM_CAP_LEVELS;
    let rem2 = rem1 / NUM_CAP_LEVELS;
    let flow_regime = rem2 % NUM_FLOW_REGIMES;
    let rem3 = rem2 / NUM_FLOW_REGIMES;
    let sed_regime = rem3 % NUM_SED_REGIMES;
    let disruption = rem3 / NUM_SED_REGIMES;
    let crn_base_id = scenario_id / NUM_POLICIES;
    let is_sentinel = scenario_id.is_multiple_of(1080) || (disruption <= 2 && sed_regime == 2 && flow_regime == 1 && cap_level == 1 && rule == 0);
    ScenarioParams {
        scenario_id,
        disruption,
        sed_regime,
        flow_regime,
        cap_level,
        rule,
        policy,
        crn_base_id,
        is_sentinel,
    }
}

pub fn crn_seed(crn_base_id: usize) -> u64 {
    let base = (crn_base_id as u64).wrapping_add(1);
    base.wrapping_mul(0xD6E8_FEB8_6659_FD93) ^ 0xA5A5_5A5A_1234_5678
}

pub fn small_grid() -> Vec<usize> {
    let mut ids = Vec::with_capacity(90);
    for d in 0..5 {
        for p in 0..NUM_POLICIES {
            let sid = ((((d * NUM_SED_REGIMES + (d % 3)) * NUM_FLOW_REGIMES + (d % 2)) * NUM_CAP_LEVELS + 1) * NUM_RULES + (d % NUM_RULES)) * NUM_POLICIES + p;
            ids.push(sid);
        }
    }
    for s in 0..5 {
        for p in 0..NUM_POLICIES {
            let sid = ((((5 * NUM_SED_REGIMES + s) * NUM_FLOW_REGIMES + (s % NUM_FLOW_REGIMES)) * NUM_CAP_LEVELS + (s % NUM_CAP_LEVELS)) * NUM_RULES + (s % NUM_RULES)) * NUM_POLICIES + p;
            ids.push(sid);
        }
    }
    ids
}
